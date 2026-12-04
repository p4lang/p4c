#include <gtest/gtest.h>

// #define PARSER_UNROLL_TIME_CHECKING

#ifdef PARSER_UNROLL_TIME_CHECKING
#include <chrono>
#endif
#include <cstdlib>

#include "frontends/common/parseInput.h"
#include "frontends/p4/frontend.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "ir/ir.h"
#include "midend/interpreter.h"
#include "midend/parserUnroll.h"
#include "test/gtest/env.h"
#include "test/gtest/helpers.h"
#include "test/gtest/midend_pass.h"

using namespace P4;

namespace P4::Test {

using P4TestContext = P4CContextWithOptions<CompilerOptions>;

class P4CParserUnroll : public P4CTest {};

const IR::P4Parser *getParser(const IR::P4Program *program) {
    // FIXME: This certainly should be improved, it should be possible to check
    // and cast at the same time
    return program->getDeclarations()
        ->where([](const IR::IDeclaration *d) { return d->is<IR::P4Parser>(); })
        ->single()
        ->to<IR::P4Parser>();
}

/// Rewrites parser
std::pair<const IR::P4Parser *, const IR::P4Parser *> rewriteParser(const IR::P4Program *program,
                                                                    CompilerOptions &options) {
    P4::FrontEnd frontend;
    program = frontend.run(options, program);
    CHECK_NULL(program);
    P4::ReferenceMap refMap;
    P4::TypeMap typeMap;

#ifdef PARSER_UNROLL_TIME_CHECKING
    using std::chrono::duration;
    using std::chrono::duration_cast;
    using std::chrono::high_resolution_clock;
    using std::chrono::milliseconds;
    auto t1 = high_resolution_clock::now();
#endif
    MidEnd midEnd(options);
    const IR::P4Program *res = program;
    midEnd.process(res);
#ifdef PARSER_UNROLL_TIME_CHECKING
    auto t2 = high_resolution_clock::now();
    auto msInt = duration_cast<milliseconds>(t2 - t1);
    std::cout << msInt.count() << std::endl;
#endif
    return std::make_pair(getParser(program), getParser(res));
}

/// Loads example from a file
const IR::P4Program *load_model(const char *curFile, CompilerOptions &options) {
    std::string includeDir = std::string(buildPath) + std::string("p4include");
    auto originalEnv = getenv("P4C_16_INCLUDE_PATH");
    setenv("P4C_16_INCLUDE_PATH", includeDir.c_str(), 1);
    options.loopsUnrolling = true;
    options.file = sourcePath;
    options.file /= "testdata/p4_16_samples";
    options.file /= curFile;
    auto program = P4::parseP4File(options);
    if (!originalEnv)
        unsetenv("P4C_16_INCLUDE_PATH");
    else
        setenv("P4C_16_INCLUDE_PATH", originalEnv, 1);
    return program;
}

std::pair<const IR::P4Parser *, const IR::P4Parser *> loadExample(
    const char *file,
    CompilerOptions::FrontendVersion langVersion = CompilerOptions::FrontendVersion::P4_16) {
    AutoCompileContext autoP4TestContext(new P4TestContext);
    auto &options = P4TestContext::get().options();
    options.langVersion = langVersion;
    const IR::P4Program *program = load_model(file, options);
    if (!program) return std::make_pair(nullptr, nullptr);
    return rewriteParser(program, options);
}

TEST_F(P4CParserUnroll, test1) {
    auto parsers = loadExample("parser-unroll-test1.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    // 2 - exclude accept and reject states
    // adding MAX_HOPS and outOfBound states
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size() - 3 - 1);
}

TEST_F(P4CParserUnroll, test2) {
    auto parsers = loadExample("parser-unroll-test2.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size() - 3 - 1);
}

TEST_F(P4CParserUnroll, test3) {
    auto parsers = loadExample("parser-unroll-test3.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size() - 4);
}

#ifdef SUPPORT_P4_14
TEST_F(P4CParserUnroll, switch_20160512) {
    auto parsers = loadExample("../p4_14_samples/switch_20160512/switch.p4",
                               CompilerOptions::FrontendVersion::P4_14);
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size() - 22 - 4 - 2);
}
#endif

TEST_F(P4CParserUnroll, header_stack_access_remover) {
    auto parsers = loadExample("parser-unroll-test4.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size() - 3);
}

TEST_F(P4CParserUnroll, noLoopsAndHeaderStacks) {
    auto parsers = loadExample("parser-unroll-test5.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size());
}

TEST_F(P4CParserUnroll, t1_Cond) {
    auto parsers = loadExample("parser-unroll-t1-cond.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size());
}

TEST_F(P4CParserUnroll, header_union) {
    auto parsers = loadExample("issue561-7-bmv2.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size());
}

TEST_F(P4CParserUnroll, stringTypes) {
    auto parsers = loadExample("issue4932.p4");
    ASSERT_TRUE(parsers.first);
    ASSERT_TRUE(parsers.second);
    ASSERT_EQ(parsers.first->states.size(), parsers.second->states.size());
}

TEST_F(P4CParserUnroll, ErrorOperandPropagation) {
    // An error on either side must propagate; it must not be replaced by the other side's value.
    P4::ReferenceMap refMap;
    P4::TypeMap typeMap;
    P4::ValueMap valueMap;
    auto *type = IR::Type_Bits::get(8);
    auto *decl = new IR::Declaration_Variable(IR::ID("e"), type);
    auto *errPath = new IR::PathExpression(new IR::Path("e"));
    refMap.setDeclaration(errPath->path, decl);
    typeMap.setType(errPath, type);
    SymbolicValue *err = new SymbolicStaticError(errPath, "Reading field from invalid header");
    valueMap.set(decl, err);
    auto *one = new IR::Constant(IR::Type_Bits::get(8), 1);

    ExpressionEvaluator ev(&refMap, &typeMap, &valueMap);
    EXPECT_EQ(err, ev.evaluate(new IR::Add(type, one, errPath), false));
    EXPECT_EQ(err, ev.evaluate(new IR::Add(type, errPath, one), false));
    EXPECT_EQ(err,
              ev.evaluate(new IR::Equ(IR::Type_Boolean::get(), IR::BoolLiteral::get(true), errPath),
                          false));
}

namespace {

const IR::P4Parser *runParsersUnrollOnSource(const std::string &source,
                                             P4::ParserConfig config = {true, false}) {
    auto test = FrontendTestCase::create(source);
    if (!test) return nullptr;
    P4::ReferenceMap refMap;
    P4::TypeMap typeMap;
    P4::ParsersUnroll unroll(config, &refMap, &typeMap);
    const IR::P4Program *program = test->program->apply(unroll);
    if (!program || P4::errorCount() > 0) return nullptr;

    // Re-run full reference resolution and type checking to verify valid IR
    // (no dangling state transitions, valid absolute header types, valid locals).
    P4::ReferenceMap checkRefMap;
    P4::TypeMap checkTypeMap;
    P4::TypeChecking tc(&checkRefMap, &checkTypeMap);
    program = program->apply(tc);
    if (!program || P4::errorCount() > 0) return nullptr;
    return getParser(program);
}

std::vector<const IR::Declaration_Variable *> getDiscardLocals(const IR::P4Parser *parser) {
    std::vector<const IR::Declaration_Variable *> result;
    for (const auto *decl : parser->parserLocals) {
        if (const auto *dv = decl->to<IR::Declaration_Variable>()) {
            if (dv->name.name.startsWith("discard")) {
                result.push_back(dv);
            }
        }
    }
    return result;
}

bool hasNonConstantStackIndex(const IR::Node *node) {
    struct Finder : public Inspector {
        bool found = false;
        void postorder(const IR::ArrayIndex *ai) override {
            if (!ai->right->is<IR::Constant>()) found = true;
        }
    } finder;
    node->apply(finder);
    return finder.found;
}

}  // namespace

TEST_F(P4CParserUnroll, OutOfRangeHeaderUnionStackExtract) {
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"(
        header Ctrl { bit<8> mode; }
        header H1 { bit<8> a; }
        header H2 { bit<16> b; }
        header_union HU { H1 h1; H2 h2; }
        header Tail { bit<8> v; }
        struct Headers { Ctrl ctrl; HU[1] ustack; Tail tail; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            int<32> index;
            state start {
                packet.extract(h.ctrl);
                index = 0;
                transition select(h.ctrl.mode) {
                    8w0: parse_first;
                    default: accept;
                }
            }
            state parse_first {
                packet.extract(h.ustack[index].h1);
                index = index + 32s1;
                transition parse_second;
            }
            state parse_second {
                packet.extract(h.ustack[index].h2);
                packet.extract(h.tail);
                transition accept;
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    const auto *parser = runParsersUnrollOnSource(source);
    ASSERT_NE(parser, nullptr);
    auto discards = getDiscardLocals(parser);
    ASSERT_EQ(discards.size(), 1U);
    EXPECT_FALSE(discards[0]->srcInfo.isValid());
    const auto *tn = discards[0]->type->to<IR::Type_Name>();
    ASSERT_NE(tn, nullptr);
    EXPECT_TRUE(tn->path->absolute);
    EXPECT_EQ(tn->path->name.name, "H2");
    EXPECT_EQ(parser->states.getDeclaration("stateOutOfBound"_cs), nullptr);
    EXPECT_FALSE(hasNonConstantStackIndex(parser));
}

TEST_F(P4CParserUnroll, OutOfRangeWideUnsignedIndex) {
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"(
        header Ctrl { bit<8> mode; }
        header H { bit<8> a; }
        header Tail { bit<8> v; }
        struct Headers { Ctrl ctrl; H[1] stack; Tail tail; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            bit<64> idx64;
            bit<128> idx128;
            state start {
                packet.extract(h.ctrl);
                idx64 = 64w0x8000000000000000;
                idx128 = 128w0x10000000000000000;
                transition select(h.ctrl.mode) {
                    8w0: ext64;
                    8w1: ext128;
                    8w2: sel64;
                    8w3: sel128;
                    default: accept;
                }
            }
            state ext64 {
                packet.extract(h.stack[idx64]);
                packet.extract(h.tail);
                transition accept;
            }
            state ext128 {
                packet.extract(h.stack[idx128]);
                packet.extract(h.tail);
                transition accept;
            }
            state sel64 {
                transition select(h.stack[idx64].a) {
                    8w0: accept;
                    default: reject;
                }
            }
            state sel128 {
                transition select(h.stack[idx128].a) {
                    8w0: accept;
                    default: reject;
                }
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    const auto *parser = runParsersUnrollOnSource(source);
    ASSERT_NE(parser, nullptr);
    auto discards = getDiscardLocals(parser);
    EXPECT_EQ(discards.size(), 2U);
    for (const auto *dv : discards) {
        EXPECT_FALSE(dv->srcInfo.isValid());
        const auto *tn = dv->type->to<IR::Type_Name>();
        ASSERT_NE(tn, nullptr);
        EXPECT_TRUE(tn->path->absolute);
    }
    EXPECT_NE(parser->states.getDeclaration("stateOutOfBound"_cs), nullptr);
    EXPECT_FALSE(hasNonConstantStackIndex(parser));
}

TEST_F(P4CParserUnroll, OutOfRangeLoopWithoutSubsequentOobReadBailsOut) {
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"(
        header Ctrl { bit<8> more; }
        header H { bit<8> a; }
        struct Headers { Ctrl ctrl; H[1] stack; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            int<32> index;
            state start {
                packet.extract(h.ctrl);
                index = 0;
                transition parse_loop;
            }
            state parse_loop {
                packet.extract(h.stack[index]);
                index = index + 32s1;
                transition select(h.ctrl.more) {
                    8w0: parse_loop;
                    default: accept;
                }
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    const auto *parser = runParsersUnrollOnSource(source);
    ASSERT_NE(parser, nullptr);
    EXPECT_EQ(getDiscardLocals(parser).size(), 0U);
    EXPECT_EQ(parser->states.getDeclaration("parse_loop1"_cs), nullptr);
    EXPECT_EQ(parser->states.getDeclaration("parse_loop2"_cs), nullptr);
}

TEST_F(P4CParserUnroll, UnknownTripCountFallbackDiscardsSiblingScratchExtract) {
    // The worklist visits the last select case first, so parse_scratch is rewritten
    // before the sibling loop forces the parser to fall back.
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"(
        header Ctrl { bit<8> mode; }
        header H { bit<8> a; }
        header Tail { bit<8> v; }
        struct Headers { Ctrl ctrl; H[1] stack; Tail tail; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            int<32> scratch_index;
            int<32> loop_index;
            state start {
                packet.extract(h.ctrl);
                scratch_index = 32s1;
                loop_index = 32s0;
                transition select(h.ctrl.mode) {
                    8w0: parse_loop;
                    default: parse_scratch;
                }
            }
            state parse_scratch {
                packet.extract(h.stack[scratch_index]);
                packet.extract(h.tail);
                transition accept;
            }
            state parse_loop {
                packet.extract(h.stack[loop_index]);
                loop_index = loop_index + 32s1;
                transition select(h.ctrl.mode) {
                    8w0: parse_loop;
                    default: accept;
                }
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    const auto *parser = runParsersUnrollOnSource(source);
    ASSERT_NE(parser, nullptr);
    EXPECT_EQ(parser->states.size(), 5U);
    EXPECT_NE(parser->states.getDeclaration(IR::ParserState::accept), nullptr);
    EXPECT_NE(parser->states.getDeclaration(IR::ParserState::reject), nullptr);

    const auto *start = parser->states.getDeclaration<IR::ParserState>(IR::ParserState::start);
    ASSERT_NE(start, nullptr);
    const auto *startSelect = start->selectExpression->to<IR::SelectExpression>();
    ASSERT_NE(startSelect, nullptr);
    ASSERT_EQ(startSelect->selectCases.size(), 2U);
    EXPECT_EQ(startSelect->selectCases.at(0)->state->path->name.name, "parse_loop"_cs);
    EXPECT_EQ(startSelect->selectCases.at(1)->state->path->name.name, "parse_scratch"_cs);

    const auto *loop = parser->states.getDeclaration<IR::ParserState>("parse_loop"_cs);
    ASSERT_NE(loop, nullptr);
    const auto *loopSelect = loop->selectExpression->to<IR::SelectExpression>();
    ASSERT_NE(loopSelect, nullptr);
    ASSERT_EQ(loopSelect->selectCases.size(), 2U);
    EXPECT_EQ(loopSelect->selectCases.at(0)->state->path->name.name, "parse_loop"_cs);
    EXPECT_EQ(loopSelect->selectCases.at(1)->state->path->name.name, IR::ParserState::accept);

    const auto *scratch = parser->states.getDeclaration<IR::ParserState>("parse_scratch"_cs);
    ASSERT_NE(scratch, nullptr);
    const auto *scratchTransition = scratch->selectExpression->to<IR::PathExpression>();
    ASSERT_NE(scratchTransition, nullptr);
    EXPECT_EQ(scratchTransition->path->name.name, IR::ParserState::accept);
    EXPECT_TRUE(hasNonConstantStackIndex(scratch));
    EXPECT_TRUE(getDiscardLocals(parser).empty());
}

TEST_F(P4CParserUnroll, ScratchLocalsNotLeakedWhenUnrollDisabledOrOrderedOrStartFallback) {
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"(
        header Ctrl { bit<8> mode; }
        header H { bit<8> a; }
        header Tail { bit<8> v; }
        struct Headers { Ctrl ctrl; H[1] stack; Tail tail; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            int<32> index;
            state start {
                packet.extract(h.ctrl);
                index = 32s1;
                transition select(h.ctrl.mode) {
                    8w0: oob_state;
                    default: accept;
                }
            }
            state oob_state {
                packet.extract(h.stack[index]);
                packet.extract(h.tail);
                transition accept;
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    // order_states = true (e.g. backends/tc): emits original states, must not leak discard locals.
    const auto *ordered = runParsersUnrollOnSource(source, {true, true});
    ASSERT_NE(ordered, nullptr);
    EXPECT_EQ(getDiscardLocals(ordered).size(), 0U);

    // unroll = false: must not leak discard locals.
    const auto *noUnroll = runParsersUnrollOnSource(source, {false, false});
    ASSERT_NE(noUnroll, nullptr);
    EXPECT_EQ(getDiscardLocals(noUnroll).size(), 0U);

    // start-state fallback (predecessor == nullptr): OOB extract followed by OOB read in start
    // falls back to cloning original start state and must not leak discard locals.
    auto startFallbackSource = P4_SOURCE(P4Headers::V1MODEL, R"(
        header H { bit<8> a; }
        struct Headers { H[1] stack; }
        struct Meta {}
        parser P(packet_in packet, out Headers h, inout Meta m,
                 inout standard_metadata_t sm) {
            int<32> index;
            state start {
                index = 32s0;
                index = index + 32s1;
                packet.extract(h.stack[index]);
                transition select(h.stack[index].a) {
                    8w0: accept;
                    default: reject;
                }
            }
        }
        control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
        control V(inout Headers h, inout Meta m) { apply {} }
        control U(inout Headers h, inout Meta m) { apply {} }
        control D(packet_out packet, in Headers h) { apply {} }
        V1Switch(P(), V(), I(), E(), U(), D()) main;
    )");
    const auto *startFallback = runParsersUnrollOnSource(startFallbackSource, {true, false});
    ASSERT_NE(startFallback, nullptr);
    EXPECT_EQ(getDiscardLocals(startFallback).size(), 0U);
}

}  // namespace P4::Test
