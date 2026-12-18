// Copyright 2016 VMware, Inc.
// SPDX-FileCopyrightText: 2016 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "simplifyDefUse.h"

#include "absl/container/flat_hash_set.h"
#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/p4/def_use.h"
#include "frontends/p4/methodInstance.h"
#include "frontends/p4/parserCallGraph.h"
#include "frontends/p4/sideEffects.h"
#include "frontends/p4/tableApply.h"
#include "frontends/p4/ternaryBool.h"
#include "lib/hash.h"

namespace P4 {

namespace {

class HasUses {
    // Set of program points whose left-hand sides are used elsewhere
    // in the program together with their use count
    absl::flat_hash_set<const IR::Node *, Util::Hash> used;

    class SliceTracker {
        const IR::Slice *trackedSlice = nullptr;
        bool active = false;
        bool overwritesPrevious(const IR::Slice *previous) {
            if (trackedSlice->getH() >= previous->getH() &&
                trackedSlice->getL() <= previous->getL())
                // current overwrites the previous
                return true;

            return false;
        }

     public:
        SliceTracker() = default;
        explicit SliceTracker(const IR::Slice *slice) : trackedSlice(slice), active(true) {}
        bool isActive() const { return active; }

        // main logic of this class
        bool overwrites(const ProgramPoint previous) {
            if (!isActive()) return false;
            if (previous.isBeforeStart()) return false;
            auto last = previous.last();
            if (auto *assign_stmt = last->to<IR::BaseAssignmentStatement>()) {
                if (auto *slice_stmt = assign_stmt->left->to<IR::Slice>()) {
                    // two slice stmts writing to same location
                    // skip use of previous if it gets overwritten
                    if (overwritesPrevious(slice_stmt)) {
                        LOG4("Skipping " << dbp(last) << " " << last);
                        return true;
                    }
                }
            }

            return false;
        }
    };

    SliceTracker tracker;

    void addUse(const ProgramPoint &point) {
        auto last = point.last();
        if (last != nullptr) {
            LOG3("Found use for " << dbp(last) << " "
                                  << (last->is<IR::Statement>() ? last : nullptr));
            used.emplace(last);
        }
    }

 public:
    HasUses() = default;
    void add(const ProgramPoints &points) {
        for (auto e : points) {
            // skips overwritten slice statements
            if (!tracker.overwrites(e)) addUse(e);
        }
    }
    // No slice filter here: the .next in 'h.s.next.x[3:0] = 2' may reject while a slice is tracked.
    void addOutputs(const ProgramPoints &points) {
        for (auto e : points) addUse(e);
    }
    bool hasUses(const IR::Node *node) const { return used.find(node) != used.end(); }

    void watchForOverwrites(const IR::Slice *slice) {
        BUG_CHECK(!tracker.isActive(), "Call to SliceTracker, but it's already active");
        tracker = SliceTracker(slice);
    }

    void doneWatching() { tracker = SliceTracker(); }
};

class HeaderDefinitions : public IHasDbPrint {
    ReferenceMap *refMap;
    TypeMap *typeMap;
    AllDefinitions *definitions;

    /// The current values of the header valid bits are stored here. If the value in the map is Yes,
    /// then the header is currently valid. If the value in the map is No, then the header is
    /// currently invalid. If the value in the map is Maybe, then the header is potentially invalid
    /// (for example, this can happen when the header is valid at the end of the then branch and
    /// invalid at the end of the else branch of an if statement, or if the header is valid entering
    /// a parser state on some input branches and invalid on some other)
    absl::flat_hash_map<const StorageLocation *, TernaryBool, Util::Hash> defs;

    /// Currently isValid() expressions in if conditions are not processed, so all headers
    /// for which isValid() is called are temporarly stored here until the end of the block
    /// or until the valid bit is changed again in the block.
    absl::flat_hash_set<const StorageLocation *, Util::Hash> notReport;

 public:
    HeaderDefinitions(ReferenceMap *refMap, TypeMap *typeMap, AllDefinitions *definitions)
        : refMap(refMap), typeMap(typeMap), definitions(definitions) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        CHECK_NULL(definitions);
    }

    void dbprint(std::ostream &out) const {
        for (auto it : defs) out << *it.first << " -> " << toString(it.second) << std::endl;
    }

    /// A helper function for getting a storage location from an expression.
    /// In case of accessing a header stack with non-constant index, it returns
    /// storage locations of all elements within the stack. In case of accessing
    /// a field of a header union within a stack (indexed with non-constant), it
    /// returns the corresponding field of all unions in the stack.
    LocationSet getStorageLocation(const IR::Expression *expression) const {
        LocationSet result;
        if (auto expr = expression->to<IR::PathExpression>()) {
            auto decl = refMap->getDeclaration(expr->path, true);
            result.add(definitions->getStorage(decl));
        } else if (auto expr = expression->to<IR::Member>()) {
            auto base_storage = getStorageLocation(expr->expr);
            for (auto bs : base_storage) {
                if (auto struct_storage = bs->to<StructLocation>()) {
                    struct_storage->addField(expr->member, &result);
                } else if (bs->is<ArrayLocation>() && (expr->member == IR::Type_Array::next ||
                                                       expr->member == IR::Type_Array::last ||
                                                       expr->member == IR::Type_Array::lastIndex)) {
                    auto array_storage = bs->to<ArrayLocation>();
                    for (auto element : *array_storage) result.add(element);
                }
            }
        } else if (auto array = expression->to<IR::ArrayIndex>()) {
            auto base_storage = getStorageLocation(array->left);
            for (auto bs : base_storage) {
                if (auto array_storage = bs->to<ArrayLocation>()) {
                    if (auto index = array->right->to<IR::Constant>()) {
                        array_storage->addElement(index->asInt(), &result);
                    } else {
                        for (auto element : *array_storage) result.add(element);
                    }
                }
            }
        }
        return result;
    }

    /// In case of a header, it simply sets its value in the map. In case
    /// of header unions and stacks, it sets the value to all their fields.
    void setValueToStorage(const StorageLocation *storage, TernaryBool value) {
        if (!storage) return;

        if (auto struct_storage = storage->to<StructLocation>()) {
            if (struct_storage->isHeader()) {
                update(struct_storage, value);
            } else {
                for (auto f : struct_storage->fields()) setValueToStorage(f, value);

                // update the valid bit of a union itself
                if (struct_storage->isHeaderUnion()) update(struct_storage, value);
            }
        } else if (auto array_storage = storage->to<ArrayLocation>()) {
            for (auto element : *array_storage) setValueToStorage(element, value);
        }
    }

    void checkLocation(const StorageLocation *storage) {
        BUG_CHECK(storage->is<StructLocation>() && (storage->to<StructLocation>()->isHeader() ||
                                                    storage->to<StructLocation>()->isHeaderUnion()),
                  "location %1% is not a header", storage->name);
    }

    bool isNonConstIndexing(const IR::Expression *expr) const {
        if (auto array = expr->to<IR::ArrayIndex>())
            if (!array->right->to<IR::Constant>()) return true;

        auto member = expr->to<IR::Member>();
        auto base = member ? member->expr : nullptr;

        if (member && base && typeMap->getType(base, true)->is<IR::Type_Array>() &&
            (member->member == IR::Type_Array::next || member->member == IR::Type_Array::last ||
             member->member == IR::Type_Array::lastIndex)) {
            return true;
        }

        return false;
    }

    void update(const StorageLocation *storage, TernaryBool valid) {
        CHECK_NULL(storage);
        checkLocation(storage);
        defs[storage] = valid;
        notReport.erase(storage);
    }

    void update(const LocationSet &locations, TernaryBool valid) {
        for (const auto *storage : locations) {
            update(storage, valid);
        }
    }

    void update(const IR::Expression *expr, TernaryBool valid) {
        CHECK_NULL(expr);

        // skipping invalidation of the whole stack
        if (isNonConstIndexing(expr) && valid != TernaryBool::Yes) return;

        auto member = expr->to<IR::Member>();
        if (member && member->expr &&
            typeMap->getType(member->expr, true)->is<IR::Type_HeaderUnion>()) {
            // accessing a field of a union of a stack of unions
            // (with non-constant indexing)
            if (isNonConstIndexing(member->expr)) {
                // skipping invalidation of the whole stack (valid isn't TernaryBool::Yes)
                if (valid == TernaryBool::Yes) {
                    // we don't invalidate other fields (if any is valid) in order to
                    // avoid false positives
                    update(getStorageLocation(expr), valid);
                }
            } else {  // constant index or accessing a field of a union which isn't in a stack
                // invalidate fields of a union
                auto baseStorage = getStorageLocation(member->expr);
                for (const auto *bs : baseStorage) {
                    setValueToStorage(bs, TernaryBool::No);
                }
                // update valid bits of a field and a union
                update(getStorageLocation(expr), valid);
                update(baseStorage, valid);
            }
            return;
        }

        update(getStorageLocation(expr), valid);
    }

    TernaryBool find(const StorageLocation *storage) const {
        CHECK_NULL(storage);

        if (notReport.count(storage)) return TernaryBool::Yes;

        return ::P4::get(defs, storage, TernaryBool::Maybe);
    }

    // result is OR operation on valid bits of all locations
    TernaryBool find(const LocationSet &locations) const {
        if (locations.isEmpty()) return TernaryBool::Yes;

        TernaryBool valid = TernaryBool::No;
        for (const auto &storage : locations) {
            TernaryBool val = find(storage);
            if (val == TernaryBool::Maybe)
                valid = val;
            else if (val == TernaryBool::Yes)
                return TernaryBool::Yes;
        }

        return valid;
    }

    TernaryBool find(const IR::Expression *expr) const {
        CHECK_NULL(expr);
        return find(getStorageLocation(expr));
    }

    void clear() { defs.clear(); }

    std::shared_ptr<HeaderDefinitions> clone() const {
        return std::make_shared<HeaderDefinitions>(*this);
    }

    bool operator==(const HeaderDefinitions &other) const {
        return defs == other.defs && notReport == other.notReport;
    }

    bool operator!=(const HeaderDefinitions &other) const { return !(*this == other); }

    std::shared_ptr<HeaderDefinitions> intersect(
        std::shared_ptr<const HeaderDefinitions> other) const {
        std::shared_ptr<HeaderDefinitions> result =
            std::make_shared<HeaderDefinitions>(refMap, typeMap, definitions);
        for (const auto &def : defs) {
            auto valid = ::P4::get(other->defs, def.first, TernaryBool::Maybe);
            result->defs.emplace(def.first, valid == def.second ? valid : TernaryBool::Maybe);
        }
        return result;
    }

    void addToNotReport(const LocationSet &locations) {
        for (const auto *storage : locations) {
            checkLocation(storage);
            notReport.emplace(storage);
            if (auto header_union = storage->to<StructLocation>())
                if (header_union->isHeaderUnion())
                    for (auto field : header_union->fields()) notReport.emplace(field);
        }
    }

    void addToNotReport(const IR::Expression *expr) {
        CHECK_NULL(expr);
        addToNotReport(getStorageLocation(expr));
    }

    void setNotReport(std::shared_ptr<const HeaderDefinitions> other) {
        notReport = other->notReport;
    }
};

// Run for each parser and control separately
// Somewhat of a misnamed pass -- the main point of this pass is to find all the uses
// of each definition, and fill in the `hasUses` output with all the definitions that have
// uses so RemoveUnused can remove unused things.  It incidentally finds uses that have
// no definitions and issues uninitialized warnings about them.
class FindUninitialized : public Inspector {
    ProgramPoint context;  // context as of the last call or state transition
    ReferenceMap *refMap;
    TypeMap *typeMap;
    AllDefinitions *definitions;
    bool lhs = false;           // checking the lhs of an assignment
    ProgramPoint currentPoint;  // context of the current expression/statement
    /// For some simple expresssions keep here the read location sets.
    /// This does not include location sets read by subexpressions.
    absl::flat_hash_map<const IR::Expression *, std::shared_ptr<const LocationSet>, Util::Hash>
        readLocations;
    /// Stores the temporary expressions so they can be reused
    absl::flat_hash_map<const IR::Declaration *, const IR::PathExpression *, Util::Hash> paths;
    HasUses &hasUses;  // output
    /// If true the current statement is unreachable
    bool unreachable = false;
    bool virtualMethod = false;

    std::shared_ptr<HeaderDefinitions> headerDefs;
    bool reportInvalidHeaders = true;

    std::shared_ptr<const LocationSet> getReads(const IR::Expression *expression,
                                                bool nonNull = false) const {
        auto result = ::P4::get(readLocations, expression);
        if (nonNull) BUG_CHECK(result != nullptr, "no locations known for %1%", dbp(expression));
        return result;
    }
    /// 'expression' is reading the 'loc' location set
    void reads(const IR::Expression *expression, std::shared_ptr<const LocationSet> loc) {
        BUG_CHECK(!unreachable, "reached an unreachable expression %1% in FindUninitialized",
                  expression);
        LOG3(expression << " reads " << loc);
        CHECK_NULL(expression);
        CHECK_NULL(loc);
        readLocations[expression] = loc;
    }
    bool setCurrent(const IR::Statement *statement) {
        currentPoint.assign(context, statement);
        return false;
    }
    profile_t init_apply(const IR::Node *root) override {
        unreachable = false;  // assume not unreachable at the start of any apply
        return Inspector::init_apply(root);
    }

    const IR::PathExpression *getExpression(const IR::Declaration *decl) {
        CHECK_NULL(decl);

        auto expr = ::P4::get(paths, decl);
        if (!expr) expr = new IR::PathExpression(decl->name);

        if (!refMap->getDeclaration(expr->path, false)) {
            refMap->setDeclaration(expr->path, decl);
            typeMap->setType(expr, typeMap->getType(decl, true));
            paths[decl] = expr;
        }
        return expr;
    }

    FindUninitialized(FindUninitialized *parent, ProgramPoint context)
        : context(context),
          refMap(parent->refMap),
          typeMap(parent->typeMap),
          definitions(parent->definitions),
          currentPoint(context),
          hasUses(parent->hasUses),
          headerDefs(parent->headerDefs),
          reportInvalidHeaders(parent->reportInvalidHeaders) {
        visitDagOnce = false;
    }

 public:
    FindUninitialized(AllDefinitions *definitions, ReferenceMap *refMap, TypeMap *typeMap,
                      HasUses &hasUses)
        : refMap(refMap),
          typeMap(typeMap),
          definitions(definitions),
          currentPoint(),
          hasUses(hasUses),
          headerDefs(std::make_shared<HeaderDefinitions>(refMap, typeMap, definitions)) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        CHECK_NULL(definitions);
        visitDagOnce = false;
    }

    // we control the traversal order manually, so we always 'prune()'
    // (return false from preorder)

    bool preorder(const IR::ParserState *state) override {
        LOG3("FU Visiting state " << state->name);
        context.assign(state);
        currentPoint.assign(state);  // point before the first statement
        visit(state->components, "components");
        if (state->selectExpression != nullptr) visit(state->selectExpression);
        context.clear();
        return false;
    }

    std::shared_ptr<Definitions> getCurrentDefinitions() const {
        auto defs = definitions->getDefinitions(currentPoint, true);
        LOG3("FU Current point is (after) " << currentPoint << " definitions are " << Log::endl
                                            << defs);
        return defs;
    }

    // Called at the beginning of controls, parsers and functions
    void initHeaderParams(const IR::ParameterList *parameters) {
        if (!parameters) return;
        for (auto p : parameters->parameters)
            if (auto storage = definitions->getStorage(p)) {
                headerDefs->setValueToStorage(storage, p->direction != IR::Direction::Out
                                                           ? TernaryBool::Yes
                                                           : TernaryBool::No);
            }
    }

    // Local headers start invalid, including temporaries created after ResetHeaders.
    void initHeaderLocal(const IR::Declaration_Variable *variable) {
        if (auto storage = definitions->getStorage(variable))
            headerDefs->setValueToStorage(storage, TernaryBool::No);
    }

    void initHeaderLocals(const IR::IndexedVector<IR::Declaration> &locals) {
        for (auto local : locals)
            if (auto variable = local->to<IR::Declaration_Variable>()) initHeaderLocal(variable);
    }

    bool preorder(const IR::Declaration_Variable *variable) override {
        initHeaderLocal(variable);
        return false;
    }

    // Mark every definition that reaches an output parameter as used.
    void recordOutputUses(const IR::ParameterList *parameters, const Definitions &defs) {
        for (auto p : parameters->parameters) {
            if (p->direction == IR::Direction::Out || p->direction == IR::Direction::InOut) {
                const auto *storage = definitions->getStorage(p);
                if (storage == nullptr) continue;
                hasUses.addOutputs(*defs.getPoints(LocationSet(storage)));
            }
        }
    }

    void checkOutParameters(const IR::IDeclaration *block, const IR::ParameterList *parameters,
                            std::shared_ptr<Definitions> defs) {
        LOG2("Checking output parameters of " << block << "; definitions are " << IndentCtl::endl
                                              << defs);
        recordOutputUses(parameters, *defs);
        for (auto p : parameters->parameters) {
            if (p->direction == IR::Direction::Out || p->direction == IR::Direction::InOut) {
                const auto *storage = definitions->getStorage(p);
                LOG3("Checking parameter: " << p);
                if (storage == nullptr) continue;

                if (typeMap->typeIsEmpty(storage->type)) continue;
                // Check uninitialized non-headers (headers can be invalid).
                // inout parameters can never match here, so we could skip them.
                auto points = defs->getPoints(storage->removeHeaders());
                if (points->containsBeforeStart())
                    warn(ErrorType::WARN_UNINITIALIZED_OUT_PARAM,
                         "out parameter '%1%' may be uninitialized when "
                         "'%2%' terminates",
                         p, block->getName());
            }
        }
    }

    // The parser may reject here, which ends it with the current values of its out parameters.
    void mayReject() {
        const auto *parser = findContext<IR::P4Parser>();
        if (parser == nullptr) return;
        recordOutputUses(parser->getApplyMethodType()->parameters, *getCurrentDefinitions());
    }

    bool preorder(const IR::P4Control *control) override {
        LOG3("FU Visiting control " << control->name << "[" << control->id << "]");
        BUG_CHECK(context.isBeforeStart(), "non-empty context in FindUnitialized::P4Control");
        currentPoint.assign(control);
        headerDefs->clear();
        initHeaderParams(control->getApplyMethodType()->parameters);
        initHeaderLocals(control->controlLocals);
        visitVirtualMethods(control->controlLocals);
        unreachable = false;
        visit(control->body);
        checkOutParameters(control, control->getApplyMethodType()->parameters,
                           getCurrentDefinitions());
        LOG3("FU Returning from " << control->name << "[" << control->id << "]");
        return false;
    }

    bool preorder(const IR::Function *func) override {
        std::shared_ptr<HeaderDefinitions> saveHeaderDefs = nullptr;
        if (virtualMethod) {
            LOG3("Virtual method");
            context = ProgramPoint::beforeStart;
            unreachable = false;
            // we must save the definitions from the outer block
            saveHeaderDefs = headerDefs->clone();
        }
        LOG3("FU Visiting function " << dbp(func) << " called by " << context);
        LOG5(func);
        ProgramPoint point(context, func);
        currentPoint = point;
        initHeaderParams(func->type->parameters);
        visit(func->body);
        bool checkReturn = !func->type->returnType->is<IR::Type_Void>();
        if (checkReturn) {
            auto defs = getCurrentDefinitions();
            // The definitions after the body of the function should
            // contain "unreachable", otherwise it means that we have
            // not executed a 'return' on all possible paths.
            if (!defs->isUnreachable())
                ::P4::error(ErrorType::ERR_INSUFFICIENT,
                            "Function '%1%' does not return a value on all paths", func);
        }

        currentPoint = point.after();
        // We now check the out parameters using the definitions
        // produced *after* the function has completed.
        LOG3("Context after function " << currentPoint);
        auto current = getCurrentDefinitions();
        checkOutParameters(func, func->type->parameters, current);
        if (saveHeaderDefs) {
            headerDefs = saveHeaderDefs;
        }
        return false;
    }

    void visitVirtualMethods(const IR::IndexedVector<IR::Declaration> &locals) {
        // We don't really know when virtual methods may be called, so
        // we visit them proactively once as if they are top-level functions.
        // During this visit the 'virtualMethod' flag is 'true'.
        // We may visit them also when they are invoked by a callee, but
        // at that time the 'virtualMethod' flag will be false.
        auto saveContext = context;
        for (auto l : locals) {
            if (auto li = l->to<IR::Declaration_Instance>()) {
                if (li->initializer) {
                    virtualMethod = true;
                    visit(li->initializer);
                    virtualMethod = false;
                }
            }
        }
        context = saveContext;
    }

    bool preorder(const IR::P4Parser *parser) override {
        LOG3("FU Visiting parser " << parser->name << "[" << parser->id << "]");
        currentPoint.assign(parser);
        headerDefs->clear();
        initHeaderParams(parser->getApplyMethodType()->parameters);
        initHeaderLocals(parser->parserLocals);
        visitVirtualMethods(parser->parserLocals);
        unreachable = false;

        auto startState = parser->getDeclByName(IR::ParserState::start)->to<IR::ParserState>();
        auto acceptState = parser->getDeclByName(IR::ParserState::accept)->to<IR::ParserState>();

        ParserCallGraph transitions("transitions");
        ComputeParserCG pcg(&transitions);
        pcg.setCalledBy(this);

        (void)parser->apply(pcg, getChildContext());
        ordered_set<const IR::ParserState *> toRun;  // worklist
        ordered_map<const IR::ParserState *, std::shared_ptr<HeaderDefinitions>> inputHeaderDefs;

        toRun.emplace(startState);
        inputHeaderDefs.emplace(startState, headerDefs);

        // We do not report warnings until we have all definitions for every parser state
        reportInvalidHeaders = false;

        while (!toRun.empty()) {
            auto state = *toRun.begin();
            toRun.erase(state);
            LOG3("Traversing " << dbp(state));

            // We need a new visitor to visit the state,
            // but we use the same data structures
            headerDefs = inputHeaderDefs[state]->clone();
            FindUninitialized fu(this, currentPoint);
            fu.setCalledBy(this);
            (void)state->apply(fu);

            auto next = transitions.getCallees(state);
            for (auto n : *next) {
                if (inputHeaderDefs.find(n) == inputHeaderDefs.end()) {
                    inputHeaderDefs[n] = headerDefs->clone();
                    toRun.emplace(n);
                } else {
                    auto newInputDefs = inputHeaderDefs[n]->intersect(headerDefs);
                    if (*newInputDefs != *inputHeaderDefs[n]) {
                        inputHeaderDefs[n] = newInputDefs;
                        toRun.emplace(n);
                    }
                }
            }
        }

        reportInvalidHeaders = true;
        for (auto state : parser->states) {
            if (inputHeaderDefs.find(state) == inputHeaderDefs.end()) {
                inputHeaderDefs.emplace(
                    state, std::make_shared<HeaderDefinitions>(refMap, typeMap, definitions));
            }
            headerDefs = inputHeaderDefs[state];
            visit(state);
        }

        headerDefs = inputHeaderDefs[acceptState];
        unreachable = false;
        ProgramPoint accept(parser->getDeclByName(IR::ParserState::accept)->getNode());
        auto acceptdefs = definitions->getDefinitions(accept, true);
        ProgramPoint reject(parser->getDeclByName(IR::ParserState::reject)->getNode());
        auto rejectdefs = definitions->getDefinitions(reject, true);

        auto outputDefs = acceptdefs->joinDefinitions(rejectdefs);
        checkOutParameters(parser, parser->getApplyMethodType()->parameters, outputDefs);
        LOG3("FU Returning from " << parser->name << "[" << parser->id << "]");
        return false;
    }

    // expr is an sub-expression that appears in the lhs of an assignment.
    // parent is one of it's parent expressions.
    //
    // When we assign to a header we are also implicitly reading the header's
    // valid flag.
    // Consider this example:
    // header H { ... };
    // H a;
    // a.x = 1;  <<< This has an effect only if a is valid.
    //               So this write actually reads the valid flag of a.
    // The function will recurse the structure of expr until it finds
    // a header and will mark the header valid bit as read.
    // It returns the LocationSet of parent.
    std::shared_ptr<const LocationSet> checkHeaderFieldWrite(const IR::Expression *expr,
                                                             const IR::Expression *parent) {
        std::shared_ptr<const LocationSet> loc;
        if (auto mem = parent->to<IR::Member>()) {
            loc = checkHeaderFieldWrite(expr, mem->expr);
            loc = loc->getField(mem->member);
        } else if (auto ai = parent->to<IR::ArrayIndex>()) {
            loc = checkHeaderFieldWrite(expr, ai->left);
            if (auto cst = ai->right->to<IR::Constant>()) {
                auto index = cst->asInt();
                loc = loc->getIndex(index);
            } else {
                // else let loc be the whole array
                loc = loc->allElements();
            }
        } else if (auto pe = parent->to<IR::PathExpression>()) {
            auto decl = refMap->getDeclaration(pe->path, true);
            auto storage = definitions->getStorage(decl);
            if (storage != nullptr)
                loc = std::make_shared<LocationSet>(storage);
            else
                loc = LocationSet::empty;
        } else if (auto slice = parent->to<IR::AbstractSlice>()) {
            loc = checkHeaderFieldWrite(expr, slice->e0);
        } else {
            BUG("%1%: unexpected expression on LHS", parent);
        }

        auto type = typeMap->getType(parent, true);
        if (type->is<IR::Type_Header>()) {
            if (expr != parent) {
                // If we are writing to an entire header (expr ==
                // parent) we are actually overwriting the valid bit
                // as well.  So we are not reading it.
                loc = loc->getValidField();
                LOG3("Expression " << expr << " reads valid bit " << loc);
                reads(expr, loc);
                registerUses(expr);
            }
        }
        return loc;
    }

    void processHeadersInAssignment(const IR::Expression *dst, const IR::Expression *src,
                                    const IR::Type *dst_type, const IR::Type *src_type) {
        if (!dst || !src || !dst_type || !src_type) return;

        if (dst_type->is<IR::Type_Header>()) {
            if (src->is<IR::InvalidHeader>()) {
                headerDefs->update(dst, TernaryBool::No);
            } else if (src->is<IR::StructExpression>() || src->is<IR::MethodCallExpression>()) {
                headerDefs->update(dst, TernaryBool::Yes);
            } else if (src_type->is<IR::Type_Header>()) {
                auto valid = headerDefs->find(src);
                headerDefs->update(dst, valid);
            } else {
                BUG("%1%: unexpected expression on RHS", src);
            }
            return;
        }

        if (auto dst_struct = dst_type->to<IR::Type_Struct>()) {
            if (auto se = src->to<IR::StructExpression>()) {
                for (auto field : dst_struct->fields) {
                    auto ftype = typeMap->getType(field, true);
                    auto member = new IR::Member(dst, field->name);
                    typeMap->setType(member, ftype);
                    auto source = se->getField(field->name);
                    auto sourceType = typeMap->getType(source->expression, true);
                    processHeadersInAssignment(member, source->expression, ftype, sourceType);
                }
            } else if (src->is<IR::MethodCallExpression>()) {
                for (const auto *s : headerDefs->getStorageLocation(dst)) {
                    headerDefs->setValueToStorage(s, TernaryBool::Yes);
                }
            } else if (src_type->to<IR::Type_Struct>()) {
                for (auto field : dst_struct->fields) {
                    auto ftype = typeMap->getType(field, true);
                    auto dst_member = new IR::Member(dst, field->name);
                    auto src_member = new IR::Member(src, field->name);
                    typeMap->setType(dst_member, ftype);
                    typeMap->setType(src_member, ftype);
                    processHeadersInAssignment(dst_member, src_member, ftype, ftype);
                }
            } else {
                BUG("%1%: unexpected expression on RHS", src);
            }
            return;
        }

        if (auto dst_headerunion = dst_type->to<IR::Type_HeaderUnion>()) {
            if (src->is<IR::InvalidHeaderUnion>()) {
                headerDefs->update(dst, TernaryBool::No);
            } else if (src->is<IR::MethodCallExpression>()) {
                for (auto s : headerDefs->getStorageLocation(dst)) {
                    headerDefs->setValueToStorage(s, TernaryBool::Yes);
                }
            } else if (src_type->is<IR::Type_HeaderUnion>()) {
                auto member = dst->to<IR::Member>();
                bool non_constant_indexing =
                    member ? headerDefs->isNonConstIndexing(member->expr) : false;

                for (auto field : dst_headerunion->fields) {
                    auto ftype = typeMap->getType(field, true);
                    auto dst_member = new IR::Member(dst, field->name);
                    auto src_member = new IR::Member(src, field->name);
                    typeMap->setType(dst_member, ftype);
                    typeMap->setType(src_member, ftype);
                    auto valid = headerDefs->find(src_member);
                    if (!non_constant_indexing || valid == TernaryBool::Yes)
                        headerDefs->update(headerDefs->getStorageLocation(dst_member), valid);
                }
                auto valid = headerDefs->find(src);
                if (!non_constant_indexing || valid == TernaryBool::Yes)
                    headerDefs->update(headerDefs->getStorageLocation(dst), TernaryBool::Yes);
            } else {
                BUG("%1%: unexpected expression on RHS", src);
            }
            return;
        }

        if (auto st = dst_type->to<IR::Type_Array>()) {
            if (!st->elementType->is<IR::Type_Header>() &&
                !st->elementType->is<IR::Type_HeaderUnion>()) {
                // Generalized arrays means we can have array of any type, and we only
                // care about arrays of headers or header_unions here
            } else if (src->is<IR::MethodCallExpression>()) {
                for (const auto *storage : headerDefs->getStorageLocation(dst)) {
                    headerDefs->setValueToStorage(storage, TernaryBool::Yes);
                }
            } else if (auto stack_exp = src->to<IR::ArrayExpression>()) {
                for (size_t index = 0; index < st->getSize(); index++) {
                    auto dst_elem = new IR::ArrayIndex(dst, new IR::Constant((uint64_t)index));
                    auto source = stack_exp->components.at(index);
                    auto src_type = typeMap->getType(source, true);
                    typeMap->setType(dst_elem, st->elementType);
                    processHeadersInAssignment(dst_elem, source, st->elementType, src_type);
                }
            } else if (src_type->is<IR::Type_Array>()) {
                auto dst_locations = headerDefs->getStorageLocation(dst);
                auto src_locations = headerDefs->getStorageLocation(src);

                if (!dst_locations.isEmpty() && !src_locations.isEmpty()) {
                    const auto *dst_storage = *dst_locations.begin();
                    const auto *src_storage = *src_locations.begin();

                    auto dst_array_storage = dst_storage->to<ArrayLocation>();
                    auto src_array_storage = src_storage->to<ArrayLocation>();
                    if (dst_array_storage && src_array_storage) {
                        auto it = src_array_storage->begin();
                        for (auto dst_element : *dst_array_storage) {
                            auto dst_header_union = dst_element->to<StructLocation>();
                            auto src_header_union = (*it)->to<StructLocation>();
                            if (dst_header_union && dst_header_union->isHeaderUnion() &&
                                src_header_union && src_header_union->isHeaderUnion()) {
                                auto field_it = src_header_union->fields().begin();
                                for (auto field : dst_header_union->fields()) {
                                    headerDefs->update(field, headerDefs->find(*field_it));
                                    ++field_it;
                                }
                            }
                            headerDefs->update(dst_element, headerDefs->find(*it));
                            ++it;
                        }
                    }
                }
            } else {
                BUG("%1%: unexpected expression on RHS", src);
            }
        }
    }

    bool preorder(const IR::BaseAssignmentStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << dbp(statement) << " " << statement << indent);
        if (!unreachable) {
            if (statement->is<IR::OpAssignmentStatement>()) visit(statement->left);
            lhs = true;
            visit(statement->left);
            checkHeaderFieldWrite(statement->left, statement->left);
            LOG3("FU Returned from " << statement->left);
            lhs = false;
            visit(statement->right);
            LOG3("FU Returned from " << statement->right);
            processHeadersInAssignment(statement->left, statement->right,
                                       typeMap->getType(statement->left, true),
                                       typeMap->getType(statement->right, true));
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    bool preorder(const IR::ReturnStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        if (!unreachable && statement->expression != nullptr)
            visit(statement->expression);
        else
            LOG3("Unreachable");
        unreachable = true;
        return setCurrent(statement);
    }

    bool preorder(const IR::ExitStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        unreachable = true;
        LOG3("Unreachable");
        return setCurrent(statement);
    }

    bool preorder(const IR::MethodCallStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        if (!unreachable)
            visit(statement->methodCall);
        else
            LOG3("Unreachable");

        return setCurrent(statement);
    }

    bool preorder(const IR::BlockStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        if (!unreachable) {
            visit(statement->components, "components");
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    bool preorder(const IR::IfStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        if (!unreachable) {
            auto saveHeaderDefsBeforeCondition = headerDefs->clone();
            visit(statement->condition);
            auto saveHeaderDefsAfterCondition = headerDefs->clone();
            currentPoint.assign(context, statement->condition);
            auto saveCurrent = currentPoint;
            auto saveUnreachable = unreachable;
            visit(statement->ifTrue);
            auto unreachableAfterThen = unreachable;
            unreachable = saveUnreachable;
            if (statement->ifFalse != nullptr) {
                currentPoint = saveCurrent;
                std::swap(headerDefs, saveHeaderDefsAfterCondition);
                visit(statement->ifFalse);
            }
            unreachable = unreachableAfterThen && unreachable;
            headerDefs = headerDefs->intersect(saveHeaderDefsAfterCondition);
            headerDefs->setNotReport(saveHeaderDefsBeforeCondition);
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    bool preorder(const IR::SwitchStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << statement << indent);
        if (!unreachable) {
            bool finalUnreachable = true;
            bool hasDefault = false;
            auto saveHeaderDefsBeforeExpr = headerDefs->clone();
            visit(statement->expression);
            auto saveHeaderDefsAfterExpr = headerDefs->clone();
            std::shared_ptr<HeaderDefinitions> finalHeaderDefs = nullptr;
            currentPoint.assign(context, statement->expression);
            auto saveCurrent = currentPoint;
            auto saveUnreachable = unreachable;
            for (auto c : statement->cases) {
                if (c->statement != nullptr) {
                    LOG3("Visiting " << c);
                    if (c->label->is<IR::DefaultExpression>()) hasDefault = true;
                    currentPoint = saveCurrent;
                    unreachable = saveUnreachable;
                    headerDefs = saveHeaderDefsAfterExpr->clone();
                    visit(c);
                    finalUnreachable = finalUnreachable && unreachable;
                    if (finalHeaderDefs) {
                        finalHeaderDefs = finalHeaderDefs->intersect(headerDefs);
                    } else {
                        finalHeaderDefs = headerDefs;
                    }
                }
            }
            unreachable = finalUnreachable;
            if (finalHeaderDefs) {
                if (hasDefault)
                    headerDefs = finalHeaderDefs;
                else
                    headerDefs = finalHeaderDefs->intersect(saveHeaderDefsAfterExpr);
            }
            headerDefs->setNotReport(saveHeaderDefsBeforeExpr);
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    bool preorder(const IR::ForStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << dbp(statement) << " " << statement << indent);
        if (!unreachable) {
            visit(statement->init, "init");
            // use the live state from the end of the loop, as that jumps to the condition
            setCurrent(statement);
            visit(statement->condition, "condition");
            visit(statement->body, "body");
            visit(statement->updates, "updates");
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    bool preorder(const IR::ForInStatement *statement) override {
        Log::TempIndent indent;
        LOG3("FU Visiting " << dbp(statement) << " " << statement << indent);
        if (!unreachable) {
            visit(statement->collection, "collection");
            lhs = true;
            visit(statement->decl, "decl");
            visit(statement->ref, "ref");
            for (const auto *l : headerDefs->getStorageLocation(statement->ref))
                headerDefs->setValueToStorage(l, TernaryBool::Yes);
            lhs = false;
            currentPoint.assign(context, statement->ref);
            visit(statement->body);
            unreachable = false;
        } else {
            LOG3("Unreachable");
        }
        return setCurrent(statement);
    }

    ////////////////// Expressions

    bool preorder(const IR::Literal *expression) override {
        reads(expression, LocationSet::empty);
        return false;
    }

    bool preorder(const IR::TypeNameExpression *expression) override {
        reads(expression, LocationSet::empty);
        return false;
    }

    // Check whether the expression is the child of a Member or
    // ArrayIndex.  I.e., for an expression such as a.x within a
    // larger expression a.x.b it returns "false".  This is because
    // the expression is not reading a.x, it is reading just a.x.b.
    // ctx must be the context of the current expression in the
    // visitor.
    bool isFinalRead(const Visitor::Context *ctx, const IR::Expression *expression) {
        if (ctx == nullptr) return true;

        // If this expression is a child of a Member or a left
        // child of an ArrayIndex then we don't report it here, only
        // in the parent.
        auto parentexp = ctx->node->to<IR::Expression>();
        if (parentexp != nullptr) {
            if (parentexp->is<IR::Member>()) return false;
            if (const auto *ai = parentexp->to<IR::ArrayIndex>()) {
                // Since we are doing the visit using a custom order,
                // ctx->child_index is not accurate, so we check
                // manually whether this is the left child.
                if (ai->left == expression) return false;
            }
        }
        return true;
    }

    // For whole-header copies, ignore uninitialized fields on control-flow
    // paths where the source header is invalid: the destination stays invalid.
    // On paths where the source is valid, its fields must be initialized;
    // setValid() alone does not initialize them.
    // Check field definitions at validity updates, before control-flow joins
    // lose the relationship between validity and field initialization.
    bool hasUninitializedFields(const StorageLocation *storage, const Definitions *defs) {
        if (!defs->getPoints(LocationSet(storage))->containsBeforeStart()) return false;
        if (auto structure = storage->to<StructLocation>()) {
            if (structure->isHeader()) {
                if (headerDefs->find(storage) == TernaryBool::No) return false;
                auto validPoints = defs->getPoints(storage->getValidBits());
                for (const auto &point : *validPoints) {
                    if (point.isBeforeStart()) return true;
                    if (auto call = point.last()->to<IR::MethodCallStatement>()) {
                        auto method = MethodInstance::resolve(call, refMap, typeMap);
                        if (auto builtin = method->to<BuiltInMethod>())
                            if (builtin->name == IR::Type_Header::setInvalid) continue;
                    }
                    auto validDefs = definitions->getDefinitions(point);
                    if (validDefs->getPoints(LocationSet(storage))->containsBeforeStart())
                        return true;
                }
                return false;
            }
            for (auto field : structure->fields())
                if (hasUninitializedFields(field, defs)) return true;
            return false;
        }
        if (auto array = storage->to<ArrayLocation>()) {
            for (auto element : *array)
                if (hasUninitializedFields(element, defs)) return true;
            return false;
        }
        return true;
    }

    // Keeps track of which expression producers have uses in the given expression
    void registerUses(const IR::Expression *expression, bool reportUninitialized = true) {
        LOG3("FU Registering uses for '" << expression << "'");
        if (!isFinalRead(getContext(), expression)) {
            LOG3("Expression '" << expression << "' is not fully read. Returning...");
            return;
        }

        auto currentDefinitions = getCurrentDefinitions();
        if (currentDefinitions->isUnreachable()) {
            LOG3("are not reachable. Returning...");
            return;
        }

        std::shared_ptr<const LocationSet> read = getReads(expression);
        if (read == nullptr || read->isEmpty()) {
            LOG3("No LocationSet for '" << expression << "'. Returning...");
            return;
        }
        LOG3("LocationSet for '" << expression << "' is <<" << read << ">>");

        auto points = currentDefinitions->getPoints(*read);

        // Copying a whole invalid header leaves the destination invalid. Its fields need not
        // be initialized, including when copying back an unwritten out header parameter.
        // Still register its uses below, and still diagnose explicit reads of its fields.
        auto type = typeMap->getType(expression, true);
        bool invalidHeader =
            type->is<IR::Type_Header>() && headerDefs->find(expression) == TernaryBool::No;
        if (reportUninitialized && !lhs && !invalidHeader && points->containsBeforeStart() &&
            hasUninitializedHeaderUnion(expression, currentDefinitions, read)) {
            // Do not report uninitialized values on the LHS.
            // This could happen if we are writing to an array element
            // with an unknown index.
            if (auto structType = type->to<IR::Type_StructLike>()) {
                for (auto field : structType->fields) {
                    auto fieldLoc = read->getField(field->name);
                    bool uninitialized = false;
                    for (auto storage : *fieldLoc)
                        uninitialized |= hasUninitializedFields(storage, currentDefinitions.get());
                    if (uninitialized) {
                        warn(ErrorType::WARN_UNINITIALIZED_USE, "%1%.%2% may be uninitialized",
                             expression, field->name.toString());
                    }
                }
            } else if (type->is<IR::Type_Base>()) {
                warn(ErrorType::WARN_UNINITIALIZED_USE, "%1% may be uninitialized", expression);
            } else {
                warn(ErrorType::WARN_UNINITIALIZED_USE, "%1% may not be completely initialized",
                     expression);
            }
        }

        hasUses.add(*points);
    }

    // Checks if header unions and header union stacks are initialized.
    // Unlike other StructLike types header unions are initialized
    // if only one member of the union is initialized.
    // Returns true if header union is uninitialized, or if the type is not,
    // or does not contain a header union.
    bool hasUninitializedHeaderUnion(const IR::Expression *expression,
                                     std::shared_ptr<const P4::Definitions> currentDefinitions,
                                     std::shared_ptr<const LocationSet> read) {
        auto type = typeMap->getType(expression, true);

        if (type->is<IR::Type_HeaderUnion>()) {
            if (isHeaderUnionUninitialized(type, currentDefinitions, read)) {
                return true;
            } else {
                return false;
            }
        } else if (type->is<IR::Type_Array>()) {
            if (isHeaderUnionStackUninitialized(type, currentDefinitions, read)) {
                return true;
            } else {
                return false;
            }
        } else {
            return true;
        }
    }

    // Checks if a header union is uninitialized
    bool isHeaderUnionUninitialized(const IR::Type *type,
                                    std::shared_ptr<const P4::Definitions> currentDefinitions,
                                    std::shared_ptr<const LocationSet> read) {
        auto huType = type->to<IR::Type_HeaderUnion>();
        for (auto header : huType->fields) {
            auto headerLoc = read->getField(header->name);
            auto points = currentDefinitions->getPoints(*headerLoc);
            if (!points->containsBeforeStart()) {
                return false;
            }
        }
        return true;
    }

    // Checks if a header union stack is uninitialized
    bool isHeaderUnionStackUninitialized(const IR::Type *type,
                                         std::shared_ptr<const P4::Definitions> currentDefinitions,
                                         std::shared_ptr<const LocationSet> read) {
        auto sType = type->to<IR::Type_Array>();
        for (unsigned int i = 0; i < sType->getSize(); i++) {
            if (sType->at(i)->is<IR::Type_HeaderUnion>()) {
                auto stackLoc = read->getIndex(i);
                if (isHeaderUnionUninitialized(sType->at(i), currentDefinitions, stackLoc)) {
                    return true;
                }
            } else {
                return true;
            }
        }
        return false;
    }

    // For the following we compute the read set and save it.
    // We check the read set later.
    bool preorder(const IR::PathExpression *expression) override {
        LOG3("FU Visiting [" << expression->id << "]: " << expression);
        if (lhs) {
            reads(expression, LocationSet::empty);
            return false;
        }
        auto decl = refMap->getDeclaration(expression->path, true);
        LOG4("Declaration for path '" << expression->path << "' is " << Log::indent << Log::endl
                                      << decl << Log::unindent);

        auto storage = definitions->getStorage(decl);
        std::shared_ptr<const LocationSet> result;
        if (storage != nullptr)
            result = std::make_shared<LocationSet>(storage);
        else
            result = LocationSet::empty;

        LOG4("LocationSet for declaration " << Log::indent << Log::endl
                                            << decl << Log::unindent << Log::endl
                                            << "is <<" << result << ">>");
        reads(expression, result);
        registerUses(expression);
        return false;
    }

    bool preorder(const IR::P4Action *action) override {
        BUG_CHECK(!isInContext<IR::P4Program>(), "Unexpected action");
        LOG3("FU Visiting action " << action);
        unreachable = false;
        currentPoint.assign(context, action);
        visit(action->body);
        checkOutParameters(action, action->parameters, getCurrentDefinitions());
        LOG3("FU Returning from " << action);
        return false;
    }

    bool preorder(const IR::P4Table *table) override {
        LOG3("FU Visiting " << table->name);
        ProgramPoint savePoint(context, table);
        currentPoint = savePoint;
        auto saveHeaderDefsBeforeKey = headerDefs->clone();
        auto key = table->getKey();
        visit(key);
        auto saveHeaderDefsAfterKey = headerDefs->clone();
        std::shared_ptr<HeaderDefinitions> finalHeaderDefs = nullptr;
        auto actions = table->getActionList();
        for (auto ale : actions->actionList) {
            BUG_CHECK(ale->expression->is<IR::MethodCallExpression>(),
                      "%1%: unexpected entry in action list", ale);
            headerDefs = saveHeaderDefsAfterKey->clone();
            visit(ale->expression);
            currentPoint = savePoint;  // restore the current point
                                       // it is modified by the inter-procedural analysis
            if (finalHeaderDefs) {
                finalHeaderDefs = finalHeaderDefs->intersect(headerDefs);
            } else {
                finalHeaderDefs = headerDefs;
            }
        }
        if (finalHeaderDefs) {
            headerDefs = finalHeaderDefs;
        }
        headerDefs->setNotReport(saveHeaderDefsBeforeKey);
        LOG3("FU Returning from " << table->name);
        return false;
    }

    void reportWarningIfInvalidHeader(const IR::Member *expression) {
        if (!reportInvalidHeaders) return;

        const auto *header = expression->expr;
        LOG3("Checking if [" << header->id << "]: " << header << " is valid");
        auto valid = headerDefs->find(header);
        if (valid == TernaryBool::Yes) {
            LOG3("accessing a field of a valid header [" << header->id << "]: " << header);
            return;
        }

        const IR::Expression *location = header;
        Util::SourceInfo argumentSource;
        const auto &accessSource = expression->srcInfo;
        const auto &headerSource = header->srcInfo;
        // After inlining, the header may point to a call argument rather than this field access.
        // Report the field access first and include the argument's location as context.
        if (accessSource.isValid() &&
            (!headerSource.isValid() ||
             accessSource.getSourceFile() != headerSource.getSourceFile() ||
             headerSource.getStart() < accessSource.getStart() ||
             accessSource.getEnd() < headerSource.getEnd())) {
            location = expression;
            argumentSource = headerSource;
        }
        const char *message = valid == TernaryBool::No
                                  ? "accessing a field of an invalid header %2%%3%"
                                  : "accessing a field of a potentially invalid header %2%%3%";
        warn(ErrorType::WARN_INVALID_HEADER, message, location, header->toString(), argumentSource);
    }

    bool preorder(const IR::MethodCallExpression *expression) override {
        LOG3("FU Visiting [" << expression->id << "]: " << expression);
        visit(expression->method);
        auto mi = MethodInstance::resolve(expression, refMap, typeMap);
        // Any call except a built-in may reject, like extract, lookahead, verify or a sub-parser.
        if (!mi->is<BuiltInMethod>()) mayReject();
        if (auto bim = mi->to<BuiltInMethod>()) {
            auto base = getReads(bim->appliedTo, true);
            cstring name = bim->name.name;
            if (name == IR::Type_Array::push_front || name == IR::Type_Array::pop_front) {
                // Reads all array fields
                reads(expression, base);
                registerUses(expression, false);
                for (const auto *s : headerDefs->getStorageLocation(bim->appliedTo))
                    headerDefs->setValueToStorage(s, TernaryBool::Yes);
                return false;
            } else if (name == IR::Type_Header::isValid) {
                auto storage = base->getField(StorageFactory::validFieldName);
                reads(expression, storage);
                registerUses(expression);
                headerDefs->addToNotReport(bim->appliedTo);
                return false;
            } else if (name == IR::Type_Header::setValid) {
                headerDefs->update(bim->appliedTo, TernaryBool::Yes);
            } else if (name == IR::Type_Header::setInvalid) {
                headerDefs->update(bim->appliedTo, TernaryBool::No);
            }
        }

        // The effect of copy-in: in arguments are read
        LOG3("Summarizing call effect on in arguments; definitions are "
             << Log::endl
             << getCurrentDefinitions());

        bool isControlOrParserApply = false;
        if (mi->isApply()) {
            auto am = mi->to<ApplyMethod>();
            isControlOrParserApply = !am->isTableApply();
        }
        for (auto p : mi->substitution.getParametersInArgumentOrder()) {
            auto expr = mi->substitution.lookup(p);
            if (p->direction != IR::Direction::Out) {
                visit(expr);
            }

            // We assume control and parser apply calls and
            // extern methods set all output headers to valid
            if (isControlOrParserApply || mi->is<ExternMethod>() || mi->is<ExternFunction>())
                continue;

            if (auto actionCall = mi->to<ActionCall>()) {
                if (auto param = actionCall->action->parameters->getParameter(p->name)) {
                    if (p->direction == IR::Direction::Out) {
                        headerDefs->setValueToStorage(definitions->getStorage(param),
                                                      TernaryBool::No);
                    } else {
                        // we can treat the argument passing as an assignment
                        auto param_expr = getExpression(param);
                        processHeadersInAssignment(param_expr, expr->expression,
                                                   typeMap->getType(param_expr, true),
                                                   typeMap->getType(expr->expression, true));
                    }
                }
            }
        }

        // directionless parameters are set by the control-plane for actions invoked by tables
        if (auto actionCall = mi->to<ActionCall>()) {
            for (auto p : actionCall->action->parameters->parameters) {
                if (p->direction == IR::Direction::None && !mi->substitution.contains(p)) {
                    headerDefs->setValueToStorage(definitions->getStorage(p), TernaryBool::Yes);
                }
            }
        }

        // Symbolically call some methods (actions and tables, extern methods)
        std::vector<const IR::IDeclaration *> callee;
        if (auto ac = mi->to<ActionCall>()) {
            callee.push_back(ac->action);
        } else if (mi->isApply()) {
            auto am = mi->to<ApplyMethod>();
            if (am->isTableApply()) {
                auto table = am->object->to<IR::P4Table>();
                callee.push_back(table);
            }
        } else if (auto em = mi->to<ExternMethod>()) {
            LOG4("##call to extern " << expression);
            callee = em->mayCall();
        }

        // We skip control and function apply calls, since we can
        // summarize their effects by assuming they write all out
        // parameters and read all in parameters and have no other
        // side effects.

        if (!callee.empty()) {
            Log::TempIndent indent;
            LOG3("Analyzing " << callee << indent);
            ProgramPoint pt(context, expression);
            FindUninitialized fu(this, pt);
            fu.setCalledBy(this);
            for (auto c : callee) (void)c->getNode()->apply(fu);
        }
        for (auto p : mi->substitution.getParametersInArgumentOrder()) {
            auto expr = mi->substitution.lookup(p);
            if (p->direction == IR::Direction::Out || p->direction == IR::Direction::InOut) {
                bool save = lhs;
                lhs = true;
                visit(expr);
                lhs = save;

                if (isControlOrParserApply || mi->is<ExternMethod>() || mi->is<ExternFunction>()) {
                    if (typeMap->getType(expr->expression, true)->is<IR::Type_Header>()) {
                        headerDefs->update(expr->expression, TernaryBool::Yes);
                    } else {
                        for (const auto *storage :
                             headerDefs->getStorageLocation(expr->expression)) {
                            headerDefs->setValueToStorage(storage, TernaryBool::Yes);
                        }
                    }
                    continue;
                }

                if (auto actionCall = mi->to<ActionCall>()) {
                    if (auto param = actionCall->action->parameters->getParameter(p->name)) {
                        auto param_expr = getExpression(param);
                        processHeadersInAssignment(expr->expression, param_expr,
                                                   typeMap->getType(expr->expression, true),
                                                   typeMap->getType(param_expr, true));
                    }
                }
            }
        }

        reads(expression, LocationSet::empty);
        return false;
    }

    bool preorder(const IR::Member *expression) override {
        LOG3("FU Visiting [" << expression->id << "]: " << expression);
        visit(expression->expr);
        LOG3("FU Returned from " << expression->expr);
        if (expression->expr->is<IR::TypeNameExpression>()) {
            // this is a constant
            reads(expression, LocationSet::empty);
            return false;
        }
        if (TableApplySolver::isHit(expression, refMap, typeMap) ||
            TableApplySolver::isActionRun(expression, refMap, typeMap))
            return false;

        auto type = typeMap->getType(expression, true);
        if (type->is<IR::Type_Method>())
            // dealt within the parent
            return false;

        auto storage = getReads(expression->expr, true);

        auto basetype = typeMap->getType(expression->expr, true);
        if (basetype->is<IR::Type_Array>()) {
            if (expression->member.name == IR::Type_Array::next ||
                expression->member.name == IR::Type_Array::last) {
                // Accessing these fields implies reading the whole stack
                // A full stack (.next) or an empty one (.last) rejects with StackOutOfBounds.
                mayReject();
                auto save = lhs;
                lhs = false;
                visit(expression->expr);
                storage = getReads(expression->expr, true);
                lhs = save;
                reads(expression, storage);
                registerUses(expression, false);
                if (!lhs && expression->member.name == IR::Type_Array::next)
                    warn(ErrorType::WARN_UNINITIALIZED, "%1%: reading uninitialized value",
                         expression);
                return false;
            } else if (expression->member.name == IR::Type_Array::lastIndex) {
                auto index = storage->getArrayLastIndex();
                reads(expression, index);
                registerUses(expression, false);
                return false;
            }
        } else if (basetype->is<IR::Type_Header>()) {
            reportWarningIfInvalidHeader(expression);
        }

        auto fields = storage->getField(expression->member);
        reads(expression, fields);
        registerUses(expression);
        return false;
    }

    bool preorder(const IR::AbstractSlice *expression) override {
        LOG3("FU Visiting [" << expression->id << "]: " << expression);

        auto *slice_stmt = findContext<IR::BaseAssignmentStatement>();
        auto *slice = expression->to<IR::Slice>();
        if (slice_stmt != nullptr && lhs && slice) {
            // track this slice statement
            hasUses.watchForOverwrites(slice);
            LOG4("Tracking " << dbp(slice_stmt) << " " << slice_stmt
                             << " for potential overwrites");
        }

        bool save = lhs;
        lhs = false;  // slices on the LHS also read the data
        visit(expression->e0);
        visit(expression->e1);  // this might not be a constant (for a PlusSlice)
        LOG3("FU Returned from " << expression);
        auto storage = getReads(expression->e0, true);
        reads(expression, storage);  // true even in LHS
        registerUses(expression);
        lhs = save;

        hasUses.doneWatching();
        return false;
    }

    void otherExpression(const IR::Expression *expression) {
        BUG_CHECK(!lhs, "%1%: unexpected operation on LHS", expression);
        LOG3("FU Visiting [" << expression->id << "]: " << expression);
        // This expression in fact reads the result of the operation,
        // which is a temporary storage location, which we do not model
        // in the def-use analysis.
        reads(expression, LocationSet::empty);
        registerUses(expression);
    }

    void postorder(const IR::Mux *expression) override { otherExpression(expression); }

    bool preorder(const IR::ArrayIndex *expression) override {
        LOG3("FU Visiting [" << expression->id << "]: " << expression);
        if (auto cst = expression->right->to<IR::Constant>()) {
            if (lhs) {
                reads(expression, LocationSet::empty);
            } else {
                auto index = cst->asInt();
                visit(expression->left);
                auto storage = getReads(expression->left, true);
                auto result = storage->getIndex(index);
                reads(expression, result);
            }
        } else {
            // We model a write with an unknown index as a read/write
            // to the whole array.
            auto save = lhs;
            lhs = false;
            visit(expression->right);
            visit(expression->left);
            auto storage = getReads(expression->left, true);
            auto result = storage->allElements();
            lhs = save;
            reads(expression, result);
        }
        registerUses(expression);
        return false;
    }

    void postorder(const IR::InvalidHeader *expression) override { otherExpression(expression); }

    void postorder(const IR::StructExpression *expression) override { otherExpression(expression); }

    void postorder(const IR::P4ListExpression *expression) override { otherExpression(expression); }

    void postorder(const IR::ArrayExpression *expression) override { otherExpression(expression); }

    void postorder(const IR::Operation_Unary *expression) override { otherExpression(expression); }

    void postorder(const IR::Operation_Binary *expression) override { otherExpression(expression); }
};

class RemoveUnused : public Transform {
    const HasUses &hasUses;
    ReferenceMap *refMap;
    TypeMap *typeMap;

 public:
    explicit RemoveUnused(const HasUses &hasUses, ReferenceMap *refMap, TypeMap *typeMap)
        : hasUses(hasUses), refMap(refMap), typeMap(typeMap) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        setName("RemoveUnused");
    }
    const IR::Node *postorder(IR::BaseAssignmentStatement *statement) override {
        if (!hasUses.hasUses(getOriginal())) {
            Log::TempIndent indent;
            LOG3("Removing statement " << getOriginal() << " " << statement << indent);
            SideEffects se(typeMap);
            se.setCalledBy(this);
            (void)statement->right->apply(se, getChildContext());

            if (se.nodeWithSideEffect != nullptr) {
                // We expect that at this point there can't be more than 1
                // method call expression in each statement.
                BUG_CHECK(se.sideEffectCount == 1, "%1%: too many side-effect in one expression",
                          statement->right);
                BUG_CHECK(se.nodeWithSideEffect->is<IR::MethodCallExpression>(),
                          "%1%: expected method call", se.nodeWithSideEffect);
                auto mce = se.nodeWithSideEffect->to<IR::MethodCallExpression>();
                return new IR::MethodCallStatement(statement->srcInfo, mce);
            }
            // removing
            return new IR::EmptyStatement(statement->srcInfo);
        }
        return statement;
    }
    const IR::Node *postorder(IR::MethodCallStatement *mcs) override {
        if (!hasUses.hasUses(getOriginal())) {
            if (SideEffects::mayHaveSideEffect(mcs->methodCall, refMap, typeMap)) {
                return mcs;
            }
            // removing
            LOG3("Removing statement " << getOriginal() << IndentCtl::indent);
            return new IR::EmptyStatement(mcs->srcInfo);
        }
        return mcs;
    }
};

// Run for each parser and control separately.
class ProcessDefUse : public PassManager {
    AllDefinitions definitions;
    HasUses hasUses;

 public:
    ProcessDefUse(ReferenceMap *refMap, TypeMap *typeMap) : definitions(refMap, typeMap) {
        passes.push_back(new ComputeWriteSet(&definitions, refMap, typeMap));
        passes.push_back(new FindUninitialized(&definitions, refMap, typeMap, hasUses));
        passes.push_back(new RemoveUnused(hasUses, refMap, typeMap));
        setName("ProcessDefUse");
    }
};
}  // namespace

const IR::Node *DoSimplifyDefUse::process(const IR::Node *node) {
    ProcessDefUse process(refMap, typeMap);
    process.setCalledBy(this);
    LOG5("ProcessDefUse of:" << Log::endl << node);
    return node->apply(process, getChildContext());
}

}  // namespace P4
