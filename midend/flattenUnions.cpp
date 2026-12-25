// Copyright 2022 Intel Corp.
// SPDX-FileCopyrightText: 2022 Intel Corp.
//
// SPDX-License-Identifier: Apache-2.0

#include "flattenUnions.h"

#include <algorithm>
#include <utility>

#include "frontends/p4/coreLibrary.h"

namespace P4 {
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
    } else if (auto lhs = left->to<IR::Member>()) {
        if (auto huType = lhs->expr->type->to<IR::Type_HeaderUnion>()) {
            auto rhs = right->to<IR::Member>();
            if (right->type->is<IR::Type_Header>() ||
                (rhs && rhs->expr->type->is<IR::Type_HeaderUnion>())) {
                //  u.h1 = my_h1 or u.h1 = u1.h1
                auto isValid =
                    new IR::Member(right->srcInfo, right, IR::ID(IR::Type_Header::isValid));
                auto result =
                    new IR::MethodCallExpression(right->srcInfo, IR::Type::Boolean::get(), isValid);
                auto trueBlock = setInvalidforRest(a, lhs, huType, lhs->member.name, true);
                auto method1 =
                    new IR::Member(left->srcInfo, left, IR::ID(IR::Type_Header::setInvalid));
                auto mc1 = new IR::MethodCallExpression(left->srcInfo, method1,
                                                        new IR::Vector<IR::Argument>());
                auto ifFalse = new IR::MethodCallStatement(mc1->srcInfo, mc1);
                auto ifStatement = new IR::IfStatement(
                    a->srcInfo, result, trueBlock->to<IR::BlockStatement>(), ifFalse);
                return ifStatement;
            }
        } else if (auto leftMem = lhs->expr->to<IR::Member>()) {  // hdr.u1.h1 or u1.h1
            // Handling hdr.u1.h1.data = <constant>
            if (auto huType = leftMem->expr->type->to<IR::Type_HeaderUnion>()) {
                // hdr.u1 or u1
                if (leftMem->type->is<IR::Type_Header>() && right->is<IR::Constant>()) {
                    // h1.data = constant
                    return setInvalidforRest(a, leftMem, huType, leftMem->member.name, true);
                }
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
    if (auto path = u->to<IR::PathExpression>())
        return refMap->getDeclaration(path->path, true)->is<IR::Declaration_Variable>();
    return false;
}

// Assumes nested structs are flattened before this pass
const IR::Node *HandleValidityHeaderUnion::postorder(IR::MethodCallStatement *mcs) {
    auto mi = P4::MethodInstance::resolve(mcs->methodCall, refMap, typeMap);
    if (auto a = mi->to<P4::BuiltInMethod>()) {
        if (a->name == "setValid") {  // hdr.u.h1.setValid() or u.h1.setValid
            if (auto m = a->appliedTo->to<IR::Member>()) {
                if (auto huType = m->expr->type->to<IR::Type_HeaderUnion>())  // u.h1  or hdr.u.h1
                    return setInvalidforRest(mcs, m, huType, m->member.name, false);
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
    auto mem = mcs->methodCall->method->to<IR::Member>();
    if (!mem) return mcs;
    bool push = mem->member == IR::Type_Array::push_front;
    if (!push && mem->member != IR::Type_Array::pop_front) return mcs;
    auto stack = typeMap->getType(mem->expr, true)->to<IR::Type_Array>();
    if (!stack) return mcs;
    auto hu = stack->elementType->to<IR::Type_HeaderUnion>();
    if (!hu) return mcs;  // regular header stacks are lowered by the backend
    auto cst = mcs->methodCall->arguments->at(0)->expression->to<IR::Constant>();
    if (!cst || !cst->fitsInt()) return mcs;

    int n = cst->asInt();
    int size = stack->getSize();
    auto srcInfo = mcs->srcInfo;
    if (n <= 0) return new IR::BlockStatement(srcInfo);

    IR::IndexedVector<IR::StatOrDecl> block;
    auto elem = [&](int i) {
        return new IR::ArrayIndex(srcInfo, mem->expr->clone(), new IR::Constant(i));
    };
    // Copy element by element. A whole-union assignment would need CopyStructures, which
    // has already run; HandleValidityHeaderUnion lowers each copy and keeps validity right.
    auto copy = [&](int dst, int src) {
        for (auto f : hu->fields)
            block.push_back(
                new IR::AssignmentStatement(srcInfo, new IR::Member(srcInfo, elem(dst), f->name),
                                            new IR::Member(srcInfo, elem(src), f->name)));
    };
    auto invalidate = [&](int i) {
        for (auto f : hu->fields) {
            auto method = new IR::Member(srcInfo, new IR::Member(srcInfo, elem(i), f->name),
                                         IR::ID(IR::Type_Header::setInvalid));
            block.push_back(new IR::MethodCallStatement(
                srcInfo,
                new IR::MethodCallExpression(srcInfo, method, new IR::Vector<IR::Argument>())));
        }
    };

    if (push) {  // shift up, invalidate the new front elements
        for (int t = size - 1; t >= n; t--) copy(t, t - n);
        for (int i = 0; i < n && i < size; i++) invalidate(i);
    } else {  // shift down, invalidate the new back elements
        for (int t = 0; t + n < size; t++) copy(t, t + n);
        for (int i = (size - n > 0 ? size - n : 0); i < size; i++) invalidate(i);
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

const IR::Node *DoFlattenHeaderUnion::preorder(IR::StructExpression *s) {
    const auto *structType = s->type->to<IR::Type_Struct>();
    if (!structType || structReplacementMap.empty()) return s;

    const bool needsFlattening = std::any_of(
        s->components.begin(), s->components.end(), [&](const IR::NamedExpression *field) {
            return structReplacementMap.contains({structType->name.name, field->name.name});
        });
    if (!needsFlattening) return s;

    // Expand u = tmp into u_a = tmp.a, u_b = tmp.b before visiting the children.
    // The Member visitor then rewrites each access to its flattened name.
    IR::IndexedVector<IR::NamedExpression> fields;
    for (const auto *field : s->components) {
        const auto it = structReplacementMap.find({structType->name.name, field->name.name});
        const auto *value = field->expression;
        const auto *hu = value->type->to<IR::Type_HeaderUnion>();

        // Only expand union references handled by postorder(IR::Member *).
        if (const bool isPathOrMember = value->is<IR::PathExpression>() || value->is<IR::Member>();
            it == structReplacementMap.end() || !hu || !isPathOrMember) {
            fields.push_back(field);
            continue;
        }
        for (const auto *member : hu->fields) {
            const auto name = it->second.at(member->name.name);
            const auto *expr = new IR::Member(value->srcInfo, value, member->name);
            fields.push_back(new IR::NamedExpression(field->srcInfo, IR::ID(name), expr));
        }
    }
    s->components = std::move(fields);
    return s;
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
