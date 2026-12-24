/*
 * Copyright 2016 VMware, Inc.
 * SPDX-FileCopyrightText: 2016 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MIDEND_PARSERUNROLL_H_
#define MIDEND_PARSERUNROLL_H_

#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/p4/callGraph.h"
#include "frontends/p4/simplify.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "frontends/p4/typeMap.h"
#include "interpreter.h"
#include "ir/ir.h"

namespace P4 {

/// Name of out of bound state
const char outOfBoundsStateName[] = "stateOutOfBound";

//////////////////////////////////////////////
// The following are for a single parser

// Represents a variable for storing indexes values for a header stack.
//
// This is a thin wrapper around a 'const IR::Member*' to (1) enforce invariants on which forms of
// Members can represent state variables and (2) enable the use of StackVariable as map keys.
//
// A Member can represent a StackVariable exactly when its qualifying variable
// (IR::Member::expr) either is a PathExpression or can represent a StackVariable.
class StackVariable {
    friend class StackVariableHash;

 public:
    /// Determines whether @expr can represent a StateVariable.
    static bool repOk(const IR::Expression *expr);

    // Implements comparisons so that StateVariables can be used as map keys.
    bool operator==(const StackVariable &other) const;

 private:
    const IR::Expression *variable;

 public:
    /// Implicitly converts IR::Expression* to a StackVariable.
    StackVariable(const IR::Expression *expr);  // NOLINT(runtime/explicit)
};

/// Class with hash function for @a StackVariable.
class StackVariableHash {
 public:
    size_t operator()(const StackVariable &var) const;
};

typedef std::unordered_map<StackVariable, size_t, StackVariableHash> StackVariableMap;
typedef std::unordered_map<StackVariable, const IR::Expression *, StackVariableHash>
    StackVariableIndexMap;

/// Information produced for a parser state by the symbolic evaluator
struct ParserStateInfo {
    friend class ParserStateRewriter;
    cstring name;  // new state name
    const IR::P4Parser *parser;
    const IR::ParserState *state;        // original state this is produced from
    const ParserStateInfo *predecessor;  // how we got here in the symbolic evaluation
    std::unique_ptr<ValueMap> before;
    IR::ParserState *newState;  // pointer to a new state
    size_t currentIndex;
    StackVariableMap statesIndexes;  // global map in state indexes
    // set of parsers' states names with are in current path.
    std::unordered_set<cstring> scenarioStates;
    std::unordered_set<cstring> scenarioHS;        // scenario header stack's operations
    StackVariableIndexMap substitutedIndexes;      // values of the evaluated indexes
    IR::IndexedVector<IR::Declaration> newLocals;  // scratch headers for out-of-range extracts
    ParserStateInfo(cstring name, const IR::P4Parser *parser, const IR::ParserState *state,
                    const ParserStateInfo *predecessor, const ValueMap &values, size_t index)
        : name(name),
          parser(parser),
          state(state),
          predecessor(predecessor),
          before(values.clone()),
          newState(nullptr),
          currentIndex(index) {
        CHECK_NULL(parser);
        CHECK_NULL(state);
        if (predecessor) {
            statesIndexes = predecessor->statesIndexes;
            scenarioHS = predecessor->scenarioHS;
            substitutedIndexes = predecessor->substitutedIndexes;
        }
    }
};

/// Information produced for a parser by the symbolic evaluator
class ParserInfo {
    friend class RewriteAllParsers;
    // Appending a state must preserve the predecessor pointers and the worklist.
    std::map<cstring, std::deque<ParserStateInfo>> states;
    std::vector<const ParserStateInfo *> ordered_states;

 public:
    ParserStateInfo *add(const IR::P4Parser *parser, const IR::ParserState *state,
                         const ParserStateInfo *predecessor, const ValueMap &values, size_t index) {
        auto &instances = states[state->name.name];
        auto &info =
            instances.emplace_back(state->name.name, parser, state, predecessor, values, index);
        if (instances.size() == 1) ordered_states.push_back(&info);
        return &info;
    }
};

typedef CallGraph<const IR::ParserState *> StateCallGraph;

/// Information about a parser in the input program
class ParserStructure {
    friend class ParserStateRewriter;
    friend class ParserSymbolicInterpreter;
    friend class AnalyzeParser;
    std::map<cstring, const IR::ParserState *> stateMap;

 public:
    const IR::P4Parser *parser;
    const IR::ParserState *start;
    ParserInfo result;
    std::optional<StateCallGraph> callGraph;
    std::map<cstring, std::set<cstring>> statesWithHeaderStacks;
    std::map<cstring, size_t> callsIndexes;  // map for curent calls of state insite current one
    void setParser(const IR::P4Parser *parser) {
        CHECK_NULL(parser);
        callGraph.emplace(parser->name.name);
        this->parser = parser;
        start = nullptr;
    }
    void addState(const IR::ParserState *state) { stateMap.emplace(state->name, state); }
    const IR::ParserState *get(cstring state) const { return ::P4::get(stateMap, state); }
    void calls(const IR::ParserState *caller, const IR::ParserState *callee) {
        callGraph->calls(caller, callee);
    }

    bool analyze(ReferenceMap *refMap, TypeMap *typeMap, bool unroll, bool &wasError);
    /// check reachability for usage of header stack
    bool reachableHSUsage(IR::ID id, const ParserStateInfo *state) const;

 protected:
    /// evaluates rechable states with HS operations for each path.
    void evaluateReachability();
    /// add HS name which is used in a current state.
    void addStateHSUsage(const IR::ParserState *state, const IR::Expression *expression);
};

class AnalyzeParser : public Inspector {
    const ReferenceMap *refMap;
    ParserStructure *current;
    const IR::ParserState *currentState;

 public:
    AnalyzeParser(const ReferenceMap *refMap, ParserStructure *current)
        : refMap(refMap), current(current), currentState(nullptr) {
        CHECK_NULL(refMap);
        CHECK_NULL(current);
        setName("AnalyzeParser");
        visitDagOnce = false;
    }

    bool preorder(const IR::P4Parser *parser) override {
        LOG2("Scanning " << parser);
        current->setParser(parser);
        return true;
    }
    bool preorder(const IR::ParserState *state) override;
    void postorder(const IR::ParserState *state) override;
    void postorder(const IR::ArrayIndex *array) override;
    void postorder(const IR::Member *member) override;
    void postorder(const IR::PathExpression *expression) override;
};

// Applied to a P4Parser object.
class ParserRewriter : public PassManager {
    ParserStructure current;
    friend class RewriteAllParsers;

 public:
    bool hasOutOfboundState;
    bool wasError;
    ParserRewriter(ReferenceMap *refMap, TypeMap *typeMap, bool unroll) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        wasError = false;
        setName("ParserRewriter");
        addPasses({
            new AnalyzeParser(refMap, &current),
            [this, refMap, typeMap, unroll](void) {
                hasOutOfboundState = current.analyze(refMap, typeMap, unroll, wasError);
            },
        });
    }
};

///////////////////////////////////////////////////////
// The following are applied to the entire program

struct ParserConfig {
    bool unroll = true;
    bool order_states = false;
};

class RewriteAllParsers : public Transform {
    ReferenceMap *refMap;
    ParserConfig config;
    TypeMap *typeMap;

 public:
    RewriteAllParsers(ReferenceMap *refMap, TypeMap *typeMap, ParserConfig config)
        : refMap(refMap), config(config), typeMap(typeMap) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        setName("RewriteAllParsers");
    }

    // start generation of a code
    const IR::Node *postorder(IR::P4Parser *parser) override {
        ParserRewriter rewriter(refMap, typeMap, config.unroll);
        rewriter.setCalledBy(this);
        parser->apply(rewriter);
        if (rewriter.wasError) {
            return parser;
        }
        /// make a new parser
        const auto &result = rewriter.current.result;
        IR::P4Parser *newParser = parser->clone();
        newParser->states.clear();
        if (rewriter.hasOutOfboundState) {
            // generating state with verify(false, error.StackOutOfBounds)
            IR::Vector<IR::Argument> *arguments = new IR::Vector<IR::Argument>();
            arguments->push_back(new IR::Argument(IR::BoolLiteral::get(false)));
            arguments->push_back(new IR::Argument(
                new IR::Member(new IR::TypeNameExpression(new IR::Type_Name(IR::ID("error"))),
                               IR::ID("StackOutOfBounds"))));
            IR::IndexedVector<IR::StatOrDecl> components;
            IR::IndexedVector<IR::Parameter> parameters;
            parameters.push_back(
                new IR::Parameter(IR::ID("check"), IR::Direction::In, IR::Type::Boolean::get()));
            parameters.push_back(new IR::Parameter(IR::ID("toSignal"), IR::Direction::In,
                                                   new IR::Type_Name(IR::ID("error"))));
            components.push_back(new IR::MethodCallStatement(new IR::MethodCallExpression(
                IR::Type::Void::get(),
                new IR::PathExpression(
                    new IR::Type_Method(IR::Type::Void::get(), new IR::ParameterList(parameters),
                                        "*method"_cs),
                    new IR::Path(IR::ID("verify"))),
                arguments)));
            auto *outOfBoundsState = new IR::ParserState(
                IR::ID(outOfBoundsStateName), components,
                new IR::PathExpression(IR::Type_State::get(),
                                       new IR::Path(IR::ParserState::reject, false)));
            newParser->states.push_back(outOfBoundsState);
        }

        if (config.order_states) {
            for (const auto *info : result.ordered_states) {
                if (rewriter.hasOutOfboundState && info->name == outOfBoundsStateName) continue;
                newParser->states.push_back(info->state);
            }
        } else {
            for (const auto &[name, instances] : result.states) {
                for (const auto &info : instances) {
                    if (!info.newState) continue;
                    if (rewriter.hasOutOfboundState &&
                        info.newState->name.name == outOfBoundsStateName)
                        continue;
                    if (config.unroll) {
                        for (const auto *decl : info.newLocals) {
                            newParser->parserLocals.push_back(decl);
                        }
                    }
                    newParser->states.push_back(info.newState);
                }
            }
        }
        // adding accept/reject
        newParser->states.push_back(new IR::ParserState(IR::ParserState::accept, nullptr));
        newParser->states.push_back(new IR::ParserState(IR::ParserState::reject, nullptr));

        return newParser;
    }
};

class ParsersUnroll : public PassManager {
 public:
    ParsersUnroll(ParserConfig config, ReferenceMap *refMap, TypeMap *typeMap) {
        // remove block statements
        passes.push_back(new SimplifyControlFlow(typeMap, false));
        passes.push_back(new TypeChecking(refMap, typeMap));
        passes.push_back(new RewriteAllParsers(refMap, typeMap, config));
        setName("ParsersUnroll");
    }
};

}  // namespace P4

#endif /* MIDEND_PARSERUNROLL_H_ */
