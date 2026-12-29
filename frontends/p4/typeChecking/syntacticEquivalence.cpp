// Copyright 2016 VMware, Inc.
// SPDX-FileCopyrightText: 2016 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "syntacticEquivalence.h"

namespace P4 {

bool SameExpression::sameType(const IR::Type *left, const IR::Type *right) const {
    auto lt = typeMap->getType(left, true);
    auto rt = typeMap->getType(right, true);
    return typeMap->equivalent(lt, rt);
}

bool SameExpression::sameExpressions(const IR::Vector<IR::Expression> *left,
                                     const IR::Vector<IR::Expression> *right) const {
    if (left->size() != right->size()) return false;
    for (unsigned i = 0; i < left->size(); i++)
        if (!sameExpression(left->at(i), right->at(i))) return false;
    return true;
}

bool SameExpression::sameExpressions(const IR::Vector<IR::Argument> *left,
                                     const IR::Vector<IR::Argument> *right) const {
    if (left->size() != right->size()) return false;
    for (unsigned i = 0; i < left->size(); i++) {
        if (left->at(i)->name != right->at(i)->name) return false;
        if (!sameExpression(left->at(i)->expression, right->at(i)->expression)) return false;
    }
    return true;
}

bool SameExpression::sameExpression(const IR::Expression *left, const IR::Expression *right) const {
    CHECK_NULL(left);
    CHECK_NULL(right);
    if (left->node_type_name() != right->node_type_name()) return false;
    if (auto lu = left->to<IR::Operation_Unary>()) {
        auto ru = right->to<IR::Operation_Unary>();
        if (auto lm = left->to<IR::Member>()) {
            auto rm = right->to<IR::Member>();
            if (lm->member != rm->member) return false;
        } else if (auto lc = left->to<IR::Cast>()) {
            auto rc = right->to<IR::Cast>();
            if (!sameType(lc->destType, rc->destType)) return false;
        }
        return sameExpression(lu->expr, ru->expr);
    } else if (auto lb = left->to<IR::Operation_Binary>()) {
        auto rb = right->to<IR::Operation_Binary>();
        return sameExpression(lb->left, rb->left) && sameExpression(lb->right, rb->right);
    } else if (auto lt = left->to<IR::Operation_Ternary>()) {
        auto rt = right->to<IR::Operation_Ternary>();
        return sameExpression(lt->e0, rt->e0) && sameExpression(lt->e1, rt->e1) &&
               sameExpression(lt->e2, rt->e2);
    } else if (auto lc = left->to<IR::Constant>()) {
        auto rc = right->to<IR::Constant>();
        // The width matters, for example, in a concatenation.
        return lc->value == rc->value && lc->type->equiv(*rc->type);
    } else if (left->is<IR::Literal>()) {
        return *left == *right;
    } else if (auto lp = left->to<IR::PathExpression>()) {
        auto ld = refMap->getDeclaration(lp->path, true);
        auto rd = refMap->getDeclaration(right->to<IR::PathExpression>()->path, true);
        return ld == rd;
    } else if (auto tn = left->to<IR::TypeNameExpression>()) {
        auto lt = tn->typeName;
        auto rt = right->to<IR::TypeNameExpression>()->typeName;
        return sameType(lt, rt);
    } else if (auto ll = left->to<IR::BaseListExpression>()) {
        auto rl = right->to<IR::BaseListExpression>();
        // The elements do not show the type of an empty P4 list or array.
        if (!left->is<IR::ListExpression>() &&
            !typeMap->equivalent(typeMap->getType(left, true), typeMap->getType(right, true)))
            return false;
        return sameExpressions(&ll->components, &rl->components);
    } else if (auto lm = left->to<IR::MethodCallExpression>()) {
        auto rm = right->to<IR::MethodCallExpression>();
        auto lp = lm->method->to<IR::PathExpression>();
        auto rp = rm->method->to<IR::PathExpression>();
        if (lp && rp) {
            // This is a call of a function. All functions are global, and the arguments, which are
            // compared below, select one of the overloaded functions with this name.
            if (lp->path->name != rp->path->name) return false;
        } else if (!sameExpression(lm->method, rm->method)) {
            return false;
        }
        if (lm->typeArguments->size() != rm->typeArguments->size()) return false;
        for (unsigned i = 0; i < lm->typeArguments->size(); i++)
            if (!sameType(lm->typeArguments->at(i), rm->typeArguments->at(i))) return false;
        return sameExpressions(lm->arguments, rm->arguments);
    } else if (auto lc = left->to<IR::ConstructorCallExpression>()) {
        auto rc = right->to<IR::ConstructorCallExpression>();
        if (!sameType(lc->constructedType, rc->constructedType)) return false;
        return sameExpressions(lc->arguments, rc->arguments);
    } else if (auto ls = left->to<IR::StructExpression>()) {
        auto rs = right->to<IR::StructExpression>();
        if (ls->structType != nullptr && rs->structType != nullptr &&
            !sameType(ls->structType, rs->structType))
            return false;
        if (ls->components.size() != rs->components.size()) return false;
        for (auto lne : ls->components) {
            auto rne = rs->components.getDeclaration(lne->name);
            if (!rne) return false;
            if (!sameExpression(lne->expression, rne->to<IR::NamedExpression>()->expression))
                return false;
        }
        return true;
    } else if (left->is<IR::DefaultExpression>() || left->is<IR::Dots>()) {
        return true;
    } else if (left->is<IR::Invalid>()) {
        // Both sides passed type checking; a bare {#} has no type or operands to compare.
        return true;
    } else if (auto lh = left->to<IR::InvalidHeader>()) {
        auto rh = right->to<IR::InvalidHeader>();
        return sameType(lh->headerType, rh->headerType);
    } else if (auto lh = left->to<IR::InvalidHeaderUnion>()) {
        auto rh = right->to<IR::InvalidHeaderUnion>();
        return sameType(lh->headerUnionType, rh->headerUnionType);
    } else {
        BUG("%1%: Unexpected expression", left);
    }
}

}  // namespace P4
