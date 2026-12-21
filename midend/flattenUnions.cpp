// Copyright 2022 Intel Corp.
// SPDX-FileCopyrightText: 2022 Intel Corp.
//
// SPDX-License-Identifier: Apache-2.0

#include "flattenUnions.h"

#include "frontends/p4/coreLibrary.h"
#include "frontends/p4/sideEffects.h"

namespace P4 {
namespace {

bool isHeaderUnionStackElement(const IR::Expression *expression, const P4::TypeMap *typeMap) {
    auto arrayIndex = expression->to<IR::ArrayIndex>();
    if (arrayIndex == nullptr) return false;
    auto arrayType = typeMap->getType(arrayIndex->left, true)->to<IR::Type_Array>();
    return arrayType != nullptr && arrayType->elementType->is<IR::Type_HeaderUnion>();
}

const IR::Declaration_Variable *getPathVariable(const IR::Expression *expression,
                                                P4::ReferenceMap *refMap) {
    auto path = expression->to<IR::PathExpression>();
    if (path == nullptr) return nullptr;
    return refMap->getDeclaration(path->path, true)->to<IR::Declaration_Variable>();
}

class CollectUnionStackTemps : public Inspector {
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;
    std::set<int> &temps;

 public:
    CollectUnionStackTemps(P4::ReferenceMap *refMap, P4::TypeMap *typeMap, std::set<int> &temps)
        : refMap(refMap), typeMap(typeMap), temps(temps) {}

    void postorder(const IR::AssignmentStatement *assignment) override {
        if (!assignment->left->type->is<IR::Type_HeaderUnion>() ||
            !assignment->right->type->is<IR::Type_HeaderUnion>())
            return;

        if (isHeaderUnionStackElement(assignment->left, typeMap)) {
            if (auto variable = getPathVariable(assignment->right, refMap))
                temps.insert(variable->clone_id);
        }
        if (isHeaderUnionStackElement(assignment->right, typeMap)) {
            if (auto variable = getPathVariable(assignment->left, refMap))
                temps.insert(variable->clone_id);
        }
    }
};

void collectUnionStackTemps(const IR::P4Program *program, P4::ReferenceMap *refMap,
                            P4::TypeMap *typeMap, std::set<int> &temps) {
    temps.clear();
    CollectUnionStackTemps collector(refMap, typeMap, temps);
    program->apply(collector);
}

const IR::Expression *cacheArrayIndices(const IR::Expression *expression, P4::ReferenceMap *refMap,
                                        P4::TypeMap *typeMap,
                                        IR::IndexedVector<IR::Declaration> &declarations,
                                        IR::IndexedVector<IR::StatOrDecl> &statements) {
    if (auto arrayIndex = expression->to<IR::ArrayIndex>()) {
        auto left = cacheArrayIndices(arrayIndex->left, refMap, typeMap, declarations, statements);
        auto index = arrayIndex->right;
        if (!index->is<IR::Constant>()) {
            auto indexType = typeMap->getType(index, true);
            BUG_CHECK(indexType != nullptr, "Missing type for l-value index %1%", index);
            auto name = refMap->newName("tmp_idx");
            declarations.push_back(
                new IR::Declaration_Variable(index->srcInfo, IR::ID(name), indexType->getP4Type()));
            auto temporary = new IR::PathExpression(index->srcInfo, new IR::Path(IR::ID(name)));
            statements.push_back(new IR::AssignmentStatement(index->srcInfo, temporary, index));
            index = temporary;
        }
        if (left == arrayIndex->left && index == arrayIndex->right) return arrayIndex;
        auto result = new IR::ArrayIndex(arrayIndex->srcInfo, left, index);
        typeMap->cloneExpressionProperties(result, arrayIndex);
        return result;
    }
    if (auto member = expression->to<IR::Member>()) {
        auto base = cacheArrayIndices(member->expr, refMap, typeMap, declarations, statements);
        if (base == member->expr) return member;
        auto result = new IR::Member(member->srcInfo, base, member->member);
        typeMap->cloneExpressionProperties(result, member);
        return result;
    }
    return expression;
}

bool hasCopyOutParameters(const P4::MethodInstance *method) {
    for (auto parameter : method->getActualParameters()->parameters) {
        if (parameter->direction == IR::Direction::Out ||
            parameter->direction == IR::Direction::InOut)
            return true;
    }
    return false;
}

/** Side-effect check for a union copy. The generic SideEffects check treats @pure calls as
 * potentially effectful, but P4 permits identical @pure calls without copy-out parameters to be
 * combined. A lowered union copy may repeat reads of its source, so allow those calls while still
 * checking their arguments.
 */
class UnionCopySideEffects : public P4::SideEffects {
    P4::TypeMap *typeMap;

 public:
    explicit UnionCopySideEffects(P4::TypeMap *typeMap)
        : P4::SideEffects(typeMap), typeMap(typeMap) {}

    void postorder(const IR::MethodCallExpression *call) override {
        auto method = P4::MethodInstance::resolve(call, this, typeMap);
        if (method && hasCopyOutParameters(method.get())) {
            sideEffectCount++;
            nodeWithSideEffect = call;
            return;
        }
        if (!P4::SideEffects::mayHaveSideEffect(call, this, typeMap)) return;
        if (method) {
            if (auto externCall = method->to<P4::ExternCall>();
                externCall && externCall->method->hasAnnotation(IR::Annotation::pureAnnotation))
                return;
            if (auto functionCall = method->to<P4::FunctionCall>();
                functionCall &&
                functionCall->function->hasAnnotation(IR::Annotation::pureAnnotation))
                return;
        }
        sideEffectCount++;
        nodeWithSideEffect = call;
    }

    static bool check(const IR::Expression *expression, const Visitor *calledBy,
                      P4::TypeMap *typeMap) {
        UnionCopySideEffects sideEffects(typeMap);
        sideEffects.setCalledBy(calledBy);
        const auto *context = calledBy == nullptr ? nullptr : calledBy->getChildContext();
        expression->apply(sideEffects, context);
        return sideEffects.nodeWithSideEffect != nullptr;
    }
};

}  // namespace

const IR::MethodCallStatement *HandleValidityHeaderUnion::processValidityForStr(
    const IR::Statement *s, const IR::Member *m, cstring headerElement, cstring setValid) {
    auto method = new IR::Member(s->srcInfo, new IR::Member(m->expr, IR::ID(headerElement)),
                                 IR::ID(setValid));
    auto mc = new IR::MethodCallExpression(s->srcInfo, method, new IR::Vector<IR::Argument>());
    return new IR::MethodCallStatement(mc->srcInfo, mc);
}

const IR::Node *HandleValidityHeaderUnion::setInvalidforRest(const IR::Statement *s,
                                                             const IR::Member *m,
                                                             const IR::Type_HeaderUnion *hu,
                                                             cstring exclude,
                                                             bool setValidforCurrMem) {
    IR::IndexedVector<IR::StatOrDecl> code_block;
    if (setValidforCurrMem) {
        code_block.push_back(processValidityForStr(s, m, exclude, IR::Type_Header::setValid));
    }

    code_block.push_back(s);

    for (auto sfu : hu->fields) {
        if (exclude != sfu->name.name) {  // setInvalid for rest of the fields
            code_block.push_back(
                processValidityForStr(s, m, sfu->name, IR::Type_Header::setInvalid));
        }
    }
    return new IR::BlockStatement(std::move(code_block));
}

const IR::Node *HandleValidityHeaderUnion::expandIsValid(
    const IR::Statement *a, const IR::MethodCallExpression *mce,
    IR::IndexedVector<IR::StatOrDecl> &code_block) {
    auto mi = P4::MethodInstance::resolve(mce, refMap, typeMap);
    if (auto bim = mi->to<P4::BuiltInMethod>()) {
        if (bim->name == "isValid") {  // hdr.u.isValid() or u.isValid
            if (auto huType = bim->appliedTo->type->to<IR::Type_HeaderUnion>()) {  // u or hdr.u
                cstring tmp = refMap->newName("tmp");
                IR::PathExpression *tmpVar = new IR::PathExpression(IR::ID(tmp));
                toInsert.push_back(
                    new IR::Declaration_Variable(IR::ID(tmp), IR::Type_Bits::get(32)));
                code_block.push_back(new IR::AssignmentStatement(
                    a->srcInfo, tmpVar, new IR::Constant(IR::Type_Bits::get(32), 0)));
                for (auto sfu : huType->fields) {
                    auto method =
                        new IR::Member(a->srcInfo, new IR::Member(bim->appliedTo, sfu->name),
                                       IR::ID(IR::Type_Header::isValid));
                    auto mc = new IR::MethodCallExpression(a->srcInfo, method,
                                                           new IR::Vector<IR::Argument>());
                    auto addOp = new IR::Add(a->srcInfo, tmpVar,
                                             new IR::Constant(IR::Type_Bits::get(32), 1));
                    auto assn = new IR::AssignmentStatement(a->srcInfo, tmpVar, addOp);
                    code_block.push_back(new IR::IfStatement(a->srcInfo, mc, assn, nullptr));
                }
                auto cond =
                    new IR::Equ(a->srcInfo, tmpVar, new IR::Constant(IR::Type_Bits::get(32), 1));
                return cond;
            }
        }
    }
    return a;
}

// u.h1 = {elem1, elem2....} => Already simplified to elementwise initialization
// u = u1 => Already simplified to elementwise copy
const IR::Node *HandleValidityHeaderUnion::postorder(IR::AssignmentStatement *a) {
    IR::IndexedVector<IR::StatOrDecl> code_block;
    auto left = a->left;
    auto right = a->right;
    if (auto mce = right->to<IR::MethodCallExpression>()) {
        // a = u.isValid() or <hdr/m>.u.isValid
        auto cond = expandIsValid(a, mce, code_block);
        if (!code_block.empty()) {
            code_block.push_back(
                new IR::AssignmentStatement(a->srcInfo, a->left, cond->to<IR::Expression>()));
            return new IR::BlockStatement(code_block);
        }
    }

    // A whole-union assignment copies the validity and data of the source union as a single
    // operation. Lower it if either side will be flattened into independent headers.
    if (left->type->is<IR::Type_HeaderUnion>()) {
        const bool flattenLeft = isFlattened(left);
        const bool flattenRight = isFlattened(right);
        if ((!flattenLeft && !flattenRight) || !right->type->is<IR::Type_HeaderUnion>()) return a;
        const bool leftHasSideEffects = UnionCopySideEffects::check(left, this, typeMap);
        const bool rightHasSideEffects = UnionCopySideEffects::check(right, this, typeMap);
        if (left->equiv(*right) && !leftHasSideEffects && !rightHasSideEffects) {
            return nullptr;
        }
        const auto *huType = left->type->to<IR::Type_HeaderUnion>();
        // Evaluate the destination before reading the source. The expanded copy uses the
        // destination for multiple member operations, and an earlier invalidation can change a
        // nonconstant index that reads from the union being assigned.
        const auto *destination = cacheArrayIndices(left, refMap, typeMap, toInsert, code_block);
        // The assignment evaluates the source selector once too. Cache its indices before taking
        // member snapshots; a side-effecting union-valued call itself cannot be repeated safely.
        const auto *source = cacheArrayIndices(right, refMap, typeMap, toInsert, code_block);
        // A source expression with side effects would be evaluated once per member. For a
        // single-member union the lowering reads it exactly once, so no rejection is needed.
        if (huType->fields.size() > 1 && UnionCopySideEffects::check(source, this, typeMap)) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "%1%: flattening a header union assignment with side effects in the source "
                        "expression is not supported",
                        source);
            return a;
        }
        std::vector<const IR::Expression *> sourceSnapshots;
        for (auto field : huType->fields) {
            auto sourceMember = new IR::Member(a->srcInfo, source, field->name);
            cstring temp = refMap->newName("tmp");
            auto type = field->type->getP4Type();
            toInsert.push_back(new IR::Declaration_Variable(IR::ID(temp), type));
            auto snapshot = new IR::PathExpression(IR::ID(temp));
            code_block.push_back(new IR::AssignmentStatement(a->srcInfo, snapshot, sourceMember));
            sourceSnapshots.push_back(snapshot);
        }
        if (flattenLeft) {
            for (auto field : huType->fields) {
                auto member = new IR::Member(a->srcInfo, destination, field->name);
                auto method =
                    new IR::Member(a->srcInfo, member, IR::ID(IR::Type_Header::setInvalid));
                auto call = new IR::MethodCallExpression(a->srcInfo, method,
                                                         new IR::Vector<IR::Argument>());
                code_block.push_back(new IR::MethodCallStatement(a->srcInfo, call));
            }
            for (unsigned i = 0; i < huType->fields.size(); i++) {
                auto field = huType->fields.at(i);
                auto source = sourceSnapshots.at(i);
                auto method = new IR::Member(a->srcInfo, source, IR::ID(IR::Type_Header::isValid));
                auto condition = new IR::MethodCallExpression(
                    a->srcInfo, IR::Type::Boolean::get(), method, new IR::Vector<IR::Argument>());
                auto member = new IR::Member(a->srcInfo, destination, field->name);
                code_block.push_back(new IR::IfStatement(
                    a->srcInfo, condition, new IR::AssignmentStatement(a->srcInfo, member, source),
                    nullptr));
            }
        } else if (!huType->fields.empty()) {
            // The destination is still union-typed. Copy only the valid source member so that
            // assigning an invalid member cannot invalidate a previously copied valid member.
            const auto firstDestination =
                new IR::Member(a->srcInfo, destination, huType->fields.front()->name);
            const auto invalidate = new IR::MethodCallStatement(
                a->srcInfo,
                new IR::MethodCallExpression(a->srcInfo,
                                             new IR::Member(a->srcInfo, firstDestination,
                                                            IR::ID(IR::Type_Header::setInvalid)),
                                             new IR::Vector<IR::Argument>()));
            const IR::Statement *copy = invalidate;
            for (size_t i = huType->fields.size(); i > 0; --i) {
                auto field = huType->fields.at(i - 1);
                auto source = sourceSnapshots.at(i - 1);
                auto method = new IR::Member(a->srcInfo, source, IR::ID(IR::Type_Header::isValid));
                auto condition = new IR::MethodCallExpression(
                    a->srcInfo, IR::Type::Boolean::get(), method, new IR::Vector<IR::Argument>());
                auto member = new IR::Member(a->srcInfo, destination, field->name);
                copy = new IR::IfStatement(a->srcInfo, condition,
                                           new IR::AssignmentStatement(a->srcInfo, member, source),
                                           copy);
            }
            code_block.push_back(copy);
        }
        return new IR::BlockStatement(a->srcInfo, std::move(code_block));
    }

    if (auto lhs = left->to<IR::Member>()) {
        if (auto huType = lhs->expr->type->to<IR::Type_HeaderUnion>()) {
            // Writes to fields of a union member do not change validity. Handle only assignments
            // to the whole member header itself.
            if (!isFlattened(lhs->expr)) return a;
            auto rhs = right->to<IR::Member>();
            if (right->type->is<IR::Type_Header>() ||
                (rhs && rhs->expr->type->is<IR::Type_HeaderUnion>())) {
                const IR::Expression *source = right;
                if (rhs && lhs->expr->equiv(*rhs->expr) && lhs->member != rhs->member) {
                    // Setting the destination valid invalidates its siblings, including the
                    // source member when both expressions refer to the same union.
                    cstring temp = refMap->newName("tmp");
                    auto type = right->type->getP4Type();
                    toInsert.push_back(new IR::Declaration_Variable(IR::ID(temp), type));
                    auto tempVar = new IR::PathExpression(IR::ID(temp));
                    code_block.push_back(new IR::AssignmentStatement(a->srcInfo, tempVar, right));
                    source = tempVar;
                }
                //  u.h1 = my_h1 or u.h1 = u1.h1
                auto isValid =
                    new IR::Member(source->srcInfo, source, IR::ID(IR::Type_Header::isValid));
                auto result = new IR::MethodCallExpression(source->srcInfo,
                                                           IR::Type::Boolean::get(), isValid);
                const IR::Statement *copy =
                    source == right ? a : new IR::AssignmentStatement(a->srcInfo, left, source);
                auto trueBlock = setInvalidforRest(copy, lhs, huType, lhs->member.name, true);
                auto method1 =
                    new IR::Member(left->srcInfo, left, IR::ID(IR::Type_Header::setInvalid));
                auto mc1 = new IR::MethodCallExpression(left->srcInfo, method1,
                                                        new IR::Vector<IR::Argument>());
                auto ifFalse = new IR::MethodCallStatement(mc1->srcInfo, mc1);
                auto falseBlock = setInvalidforRest(ifFalse, lhs, huType, lhs->member.name, false);
                auto ifStatement =
                    new IR::IfStatement(a->srcInfo, result, trueBlock->to<IR::BlockStatement>(),
                                        falseBlock->to<IR::BlockStatement>());
                if (source != right) {
                    code_block.push_back(ifStatement);
                    return new IR::BlockStatement(a->srcInfo, std::move(code_block));
                }
                return ifStatement;
            }
        }
    }
    return a;
}

const IR::Node *HandleValidityHeaderUnion::postorder(IR::IfStatement *a) {
    IR::IndexedVector<IR::StatOrDecl> code_block;
    if (auto mce = a->condition->to<IR::MethodCallExpression>()) {
        auto cond = expandIsValid(a, mce, code_block);
        if (!code_block.empty()) {
            code_block.push_back(
                new IR::IfStatement(a->srcInfo, cond->to<IR::Expression>(), a->ifTrue, a->ifFalse));
            return new IR::BlockStatement(code_block);
        }
    }
    return a;
}

const IR::Node *HandleValidityHeaderUnion::postorder(IR::SwitchStatement *a) {
    IR::IndexedVector<IR::StatOrDecl> code_block;
    if (auto mce = a->expression->to<IR::MethodCallExpression>()) {
        auto cond = expandIsValid(a, mce, code_block);
        if (!code_block.empty()) {
            code_block.push_back(
                new IR::SwitchStatement(a->srcInfo, cond->to<IR::Expression>(), a->cases));
            return new IR::BlockStatement(code_block);
        }
    }
    return a;
}

// True if DoFlattenHeaderUnion splits this union into separate headers
bool HandleValidityHeaderUnion::isFlattened(const IR::Expression *u) const {
    if (u->is<IR::ArrayIndex>()) return flattenStacks;
    if (auto mem = u->to<IR::Member>()) return mem->expr->type->is<IR::Type_Struct>();
    if (auto variable = getPathVariable(u, refMap))
        return retainedUnionStackTemps.find(variable->clone_id) == retainedUnionStackTemps.end();
    return false;
}

const IR::Node *HandleValidityHeaderUnion::preorder(IR::P4Program *program) {
    if (!flattenStacks) collectUnionStackTemps(program, refMap, typeMap, retainedUnionStackTemps);
    return program;
}

// Assumes nested structs are flattened before this pass
const IR::Node *HandleValidityHeaderUnion::postorder(IR::MethodCallStatement *mcs) {
    auto mi = P4::MethodInstance::resolve(mcs->methodCall, refMap, typeMap);
    if (auto a = mi->to<P4::BuiltInMethod>()) {
        if (a->name == "setValid" || a->name == "setInvalid") {
            // hdr.u.h1.setValid()/setInvalid() or u.h1.setValid()/setInvalid()
            if (auto m = a->appliedTo->to<IR::Member>()) {
                if (auto huType = m->expr->type->to<IR::Type_HeaderUnion>();
                    huType && isFlattened(m->expr)) {  // u.h1 or hdr.u.h1
                    return setInvalidforRest(mcs, m, huType, m->member.name, false);
                }
            }
        }
    } else if (auto em = mi->to<P4::ExternMethod>()) {
        auto &corelib = P4CoreLibrary::instance();
        if (em->actualExternType->name == corelib.packetIn.name &&
            em->method->name == corelib.packetIn.extract.name) {  // pkt.extract(hdr.u.h1)
            if (auto m = mcs->methodCall->arguments->at(0)->expression->to<IR::Member>()) {
                auto huType = m->expr->type->to<IR::Type_HeaderUnion>();
                if (huType && isFlattened(m->expr))
                    return setInvalidforRest(mcs, m, huType, m->member.name, false);
            }
        }
    }
    return mcs;
}

const IR::Node *HandleValidityHeaderUnion::postorder(IR::P4Action *action) {
    if (toInsert.empty()) return action;
    auto body = new IR::BlockStatement(action->body->srcInfo, action->body->annotations);
    for (auto a : toInsert) body->push_back(a);
    for (auto s : action->body->components) body->push_back(s);
    action->body = body;
    toInsert.clear();
    return action;
}

const IR::Node *HandleValidityHeaderUnion::postorder(IR::P4Parser *parser) {
    if (toInsert.empty()) return parser;
    parser->parserLocals.append(toInsert);
    toInsert.clear();
    return parser;
}

const IR::Node *HandleValidityHeaderUnion::postorder(IR::P4Control *control) {
    if (toInsert.empty()) return control;
    control->controlLocals.append(toInsert);
    toInsert.clear();
    return control;
}

const IR::Node *DoExpandHeaderUnionStackPushPop::postorder(IR::MethodCallStatement *mcs) {
    auto member = mcs->methodCall->method->to<IR::Member>();
    if (member == nullptr) return mcs;
    bool push = member->member == IR::Type_Array::push_front;
    if (!push && member->member != IR::Type_Array::pop_front) return mcs;
    auto stack = typeMap->getType(member->expr, true)->to<IR::Type_Array>();
    if (stack == nullptr) return mcs;
    auto headerUnion = stack->elementType->to<IR::Type_HeaderUnion>();
    if (headerUnion == nullptr) return mcs;
    auto count = mcs->methodCall->arguments->at(0)->expression->to<IR::Constant>();
    if (count == nullptr || !count->fitsInt()) return mcs;

    int n = count->asInt();
    int size = stack->getSize();
    auto srcInfo = mcs->srcInfo;
    if (n <= 0) return new IR::BlockStatement(srcInfo);

    IR::IndexedVector<IR::StatOrDecl> block;
    auto element = [&](int index) {
        return new IR::ArrayIndex(srcInfo, member->expr->clone(), new IR::Constant(index));
    };
    auto copy = [&](int destination, int source) {
        block.push_back(
            new IR::AssignmentStatement(srcInfo, element(destination), element(source)));
    };
    auto invalidate = [&](int index) {
        if (headerUnion->fields.empty()) return;
        auto header = new IR::Member(srcInfo, element(index), headerUnion->fields.front()->name);
        auto method = new IR::Member(srcInfo, header, IR::ID(IR::Type_Header::setInvalid));
        auto call = new IR::MethodCallExpression(srcInfo, method, new IR::Vector<IR::Argument>());
        block.push_back(new IR::MethodCallStatement(srcInfo, call));
    };

    if (push) {
        for (int index = size - 1; index >= n; index--) copy(index, index - n);
        for (int index = 0; index < n && index < size; index++) invalidate(index);
    } else {
        for (int index = 0; index + n < size; index++) copy(index, index + n);
        for (int index = (size - n > 0 ? size - n : 0); index < size; index++) invalidate(index);
    }
    return new IR::BlockStatement(srcInfo, std::move(block));
}

bool DoFlattenHeaderUnionStack::hasHeaderUnionStackField(IR::Type_Struct *s) {
    for (auto sf : s->fields) {
        auto ftype = typeMap->getType(sf, true);
        if (auto hus = ftype->to<IR::Type_Array>()) {
            if (hus->elementType->is<IR::Type_HeaderUnion>()) return true;
        }
    }
    return false;
}

// Handle header union stack variable as struct field
const IR::Node *DoFlattenHeaderUnionStack::postorder(IR::Type_Struct *s) {
    if (!hasHeaderUnionStackField(s)) {
        return s;
    }

    IR::IndexedVector<IR::StructField> fields;
    std::vector<cstring> indexVec;
    for (auto sf : s->fields) {
        auto ftype = typeMap->getType(sf, true);
        if (auto hus = ftype->to<IR::Type_Array>()) {
            if (hus->elementType->is<IR::Type_HeaderUnion>()) {
                size_t stackSize = hus->getSize();
                for (size_t i = 0; i < stackSize; i++) {
                    cstring uName = refMap->newName(sf->name.name + Util::toString(i));
                    fields.push_back(new IR::StructField(IR::ID(uName), hus->at(i)->getP4Type()));
                    indexVec.push_back(uName);
                }
                stackFieldMap.emplace(std::make_pair(s->name.name, sf->name.name), indexVec);
                indexVec.clear();
            } else {
                fields.push_back(sf);
            }
        } else {
            fields.push_back(sf);
        }
    }
    auto s1 = new IR::Type_Struct(s->name, s->annotations, fields);
    return s1;
}

// Handle header union stack variable as local variable
const IR::Node *DoFlattenHeaderUnionStack::postorder(IR::Declaration_Variable *dv) {
    auto ftype = typeMap->getTypeType(dv->type, true);
    IR::IndexedVector<IR::Declaration> toInsert;
    std::vector<cstring> indexVec;
    if (auto hus = ftype->to<IR::Type_Array>()) {
        if (hus->elementType->is<IR::Type_HeaderUnion>()) {
            size_t stackSize = hus->getSize();
            for (size_t i = 0; i < stackSize; i++) {
                cstring uName = refMap->newName(dv->name.name + Util::toString(i));
                indexVec.push_back(uName);
                toInsert.push_back(
                    new IR::Declaration_Variable(IR::ID(uName), hus->at(i)->getP4Type()));
            }
            stackMap.emplace(dv->name.name, indexVec);
            replaceDVMap.emplace(dv, toInsert);
            indexVec.clear();
        }
    }

    return dv;
}

/* Replace all occurence of header union stack element references with the header union variables */
const IR::Node *DoFlattenHeaderUnionStack::postorder(IR::ArrayIndex *e) {
    auto ftype = typeMap->getType(e->left, true);
    if (auto stack = ftype->to<IR::Type_Array>()) {
        unsigned stackSize = stack->size->to<IR::Constant>()->asUnsigned();
        if (stack->elementType->is<IR::Type_HeaderUnion>()) {
            if (!e->right->is<IR::Constant>()) {
                ::P4::error(
                    ErrorType::ERR_INVALID,
                    "Target expects constant array indices for accessing header union stack "
                    "elements, %1% is not a constant",
                    e->right);
                return e;
            }
            unsigned cst = e->right->to<IR::Constant>()->asUnsigned();
            if (cst >= stackSize)
                ::P4::error(ErrorType::ERR_OVERLIMIT, "Array index out of bound for %1%", e);
            if (auto mem = e->left->to<IR::Member>()) {
                auto ownerType = mem->expr->type->checkedTo<IR::Type_Struct>();
                auto key = std::make_pair(ownerType->name.name, mem->member.name);
                auto names = stackFieldMap.find(key);
                BUG_CHECK(names != stackFieldMap.end() && names->second.size() > cst,
                          "Header stack element mapping not found for %1%", e);
                auto member =
                    new IR::Member(stack->elementType, mem->expr, IR::ID(names->second[cst]));
                return member;
            } else if (auto path = e->left->to<IR::PathExpression>()) {
                auto uName = stackMap[path->path->name.name];
                BUG_CHECK(uName.size() > cst, "Header stack element mapping not found for %1%", e);
                auto path1 =
                    new IR::PathExpression(stack->elementType, new IR::Path(IR::ID(uName[cst])));
                return path1;
            } else {
                BUG("Unsupported node type for header union stack element %1%",
                    e->left->to<IR::Node>()->node_type_name());
            }
        } else {
            return e;
        }
    }
    return e;
}

bool DoFlattenHeaderUnion::hasHeaderUnionField(IR::Type_Struct *s) {
    for (auto sf : s->fields) {
        auto ftype = typeMap->getType(sf, true);
        if (ftype->is<IR::Type_HeaderUnion>()) {
            return true;
        }
    }
    return false;
}

const IR::Node *DoFlattenHeaderUnion::preorder(IR::P4Program *program) {
    if (!flattenStacks) collectUnionStackTemps(program, refMap, typeMap, retainedUnionStackTemps);
    return program;
}

const IR::Node *DoFlattenHeaderUnion::postorder(IR::Type_Struct *s) {
    if (hasHeaderUnionField(s)) {
        IR::IndexedVector<IR::StructField> fields;
        for (auto sf : s->fields) {
            auto ftype = typeMap->getType(sf, true);
            if (ftype->is<IR::Type_HeaderUnion>()) {
                std::map<cstring, cstring> fieldMap;
                for (auto sfu : ftype->to<IR::Type_HeaderUnion>()->fields) {
                    cstring uName = refMap->newName(sf->name.name + "_" + sfu->name.name);
                    auto uType = sfu->type->getP4Type();
                    fieldMap.emplace(sfu->name.name, uName);
                    fields.push_back(new IR::StructField(IR::ID(uName), uType));
                }
                structReplacementMap.emplace(std::make_pair(s->name.name, sf->name.name), fieldMap);
            } else {
                fields.push_back(sf);
            }
        }
        return new IR::Type_Struct(s->name, s->annotations, fields);
    }
    return s;
}

const IR::Node *DoFlattenHeaderUnion::postorder(IR::Declaration_Variable *dv) {
    if (retainedUnionStackTemps.find(dv->clone_id) != retainedUnionStackTemps.end()) {
        return dv;
    }
    auto ftype = typeMap->getTypeType(dv->type, true);
    if (ftype->is<IR::Type_HeaderUnion>()) {
        std::map<cstring, cstring> fieldMap;
        IR::IndexedVector<IR::Declaration> toInsert;
        for (auto sfu : ftype->to<IR::Type_HeaderUnion>()->fields) {
            cstring uName = refMap->newName(dv->name.name + "_" + sfu->name.name);
            auto uType = sfu->type->getP4Type();
            fieldMap.emplace(sfu->name.name, uName);
            toInsert.push_back(new IR::Declaration_Variable(IR::ID(uName), uType));
        }
        replacementMap.emplace(dv->name.name, fieldMap);
        replaceDVMap.emplace(dv, toInsert);
    }
    return dv;
}

const IR::Node *DoFlattenHeaderUnion::postorder(IR::Member *m) {
    if (m->expr->type->to<IR::Type_HeaderUnion>()) {
        if (auto huf = m->expr->to<IR::Member>()) {
            auto ownerType = huf->expr->type->to<IR::Type_Struct>();
            if (ownerType != nullptr) {
                auto key = std::make_pair(ownerType->name.name, huf->member.name);
                auto fields = structReplacementMap.find(key);
                if (fields != structReplacementMap.end()) {
                    auto replacement = fields->second.find(m->member.name);
                    if (replacement != fields->second.end()) {
                        return new IR::Member(huf->expr, IR::ID(replacement->second));
                    }
                }
            }
            return m;
        } else if (auto huf = m->expr->to<IR::PathExpression>()) {
            if (replacementMap.count(huf->path->name.name)) {
                if (replacementMap.at(huf->path->name.name).count(m->member.name)) {
                    auto newHuName = replacementMap.at(huf->path->name.name).at(m->member.name);
                    return new IR::PathExpression(IR::ID(newHuName));
                }
            }
            return m;
        }
    }
    return m;
}
const IR::Node *DoFlattenHeaderUnion::postorder(IR::P4Action *action) {
    auto actiondecls = action->body->components;
    for (auto rdv : replaceDVMap) {
        if (auto decl = action->getDeclByName(rdv.first->name.name)) {
            for (auto it = actiondecls.begin(); it != actiondecls.end(); it++) {
                auto d = *it;
                if (d->is<IR::Declaration>() && decl->is<IR::Declaration>()) {
                    auto dName = d->to<IR::Declaration>()->name.name;
                    auto declName = decl->to<IR::Declaration>()->name.name;
                    if (dName == declName) {
                        actiondecls.insert(it, rdv.second.begin(), rdv.second.end());
                    }
                }
            }
        }
    }
    auto body = new IR::BlockStatement(action->body->srcInfo, action->body->annotations);
    for (auto a : actiondecls) body->push_back(a);
    action->body = body;
    return action;
}

const IR::Node *DoFlattenHeaderUnion::postorder(IR::P4Parser *parser) {
    auto parserdecls = parser->parserLocals;
    for (auto rdv : replaceDVMap) {
        if (auto decl = parser->getDeclByName(rdv.first->name.name)) {
            auto it = std::find(parserdecls.begin(), parserdecls.end(), decl);
            if (it != parserdecls.end()) {
                parserdecls.insert(it, rdv.second.begin(), rdv.second.end());
            }
        }
    }
    parser->parserLocals = parserdecls;

    return parser;
}

const IR::Node *DoFlattenHeaderUnion::postorder(IR::P4Control *control) {
    auto controldecls = control->controlLocals;
    for (auto rdv : replaceDVMap) {
        if (auto decl = control->getDeclByName(rdv.first->name.name)) {
            auto it = std::find(controldecls.begin(), controldecls.end(), decl);
            if (it != controldecls.end()) {
                controldecls.insert(it, rdv.second.begin(), rdv.second.end());
            }
        }
    }
    control->controlLocals = controldecls;
    return control;
}
}  // namespace P4
