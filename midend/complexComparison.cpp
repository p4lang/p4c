// Copyright 2017 VMware, Inc.
// SPDX-FileCopyrightText: 2017 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "complexComparison.h"

namespace P4 {

namespace {

/// @returns the element of @p tuple at @p index. @p tuple is a list, a choice between two tuples,
/// or any other expression with a tuple type, such as a variable.
const IR::Expression *tupleElement(Util::SourceInfo srcInfo, const IR::Expression *tuple,
                                   size_t index) {
    if (auto list = tuple->to<IR::ListExpression>()) return list->components.at(index);
    if (auto mux = tuple->to<IR::Mux>()) {
        return new IR::Mux(srcInfo, mux->e0, tupleElement(srcInfo, mux->e1, index),
                           tupleElement(srcInfo, mux->e2, index));
    }
    return new IR::ArrayIndex(srcInfo, tuple, new IR::Constant(index));
}

}  // namespace

const IR::Expression *RemoveComplexComparisons::explode(Util::SourceInfo srcInfo,
                                                        const IR::Type *leftType,
                                                        const IR::Expression *left,
                                                        const IR::Type *rightType,
                                                        const IR::Expression *right) {
    // we allow several cases
    // header == header
    // header == list
    // list == header
    // list == list
    // tuple == tuple
    // tuple == list
    // list == tuple
    // struct == struct
    // array == array
    // struct == list
    // list == struct

    auto rightTuple = rightType->to<IR::Type_BaseList>();
    auto leftTuple = leftType->to<IR::Type_BaseList>();
    if (leftTuple && !rightTuple)
        // put the tuple on the right if it is the only one,
        // so we handle fewer cases
        return explode(srcInfo, rightType, right, leftType, left);

    if (auto ht = leftType->to<IR::Type_Header>()) {
        auto lmethod = new IR::Member(left, IR::Type_Header::isValid);
        const IR::Expression *lvalid;
        if (left->is<IR::StructExpression>()) {
            // A header defined this way is always valid
            lvalid = new IR::BoolLiteral(true);
        } else {
            lvalid = new IR::MethodCallExpression(srcInfo, lmethod);
        }
        auto linvalid = new IR::LNot(srcInfo, lvalid);

        const IR::Expression *rvalid;
        if (!rightTuple) {
            if (right->is<IR::StructExpression>()) {
                rvalid = new IR::BoolLiteral(true);
            } else {
                auto rmethod = new IR::Member(right, IR::Type_Header::isValid);
                rvalid = new IR::MethodCallExpression(srcInfo, rmethod);
            }
        } else {
            rvalid = new IR::BoolLiteral(true);
        }

        auto rinvalid = new IR::LNot(srcInfo, rvalid);
        auto invalid = new IR::LAnd(srcInfo, linvalid, rinvalid);
        auto valid = new IR::LAnd(srcInfo, lvalid, rvalid);
        size_t index = 0;
        for (auto f : ht->fields) {
            auto ftype = f->type;
            auto fleft = new IR::Member(srcInfo, left, f->name);
            const IR::Expression *fright;
            const IR::Type *rightType;
            if (!rightTuple) {
                if (auto si = right->to<IR::StructExpression>()) {
                    auto nf = si->components.getDeclaration<IR::NamedExpression>(f->name);
                    CHECK_NULL(nf);
                    fright = nf->expression;
                } else {
                    fright = new IR::Member(srcInfo, right, f->name);
                }
                rightType = f->type;
            } else {
                fright = tupleElement(srcInfo, right, index);
                rightType = rightTuple->components.at(index);
            }
            auto rec = explode(srcInfo, ftype, fleft, rightType, fright);
            valid = new IR::LAnd(srcInfo, valid, rec);
            index++;
        }
        auto result = new IR::LOr(srcInfo, invalid, valid);
        return result;
    } else if (auto st = leftType->to<IR::Type_StructLike>()) {
        // Works for structs and unions
        const IR::Expression *result = new IR::BoolLiteral(true);
        size_t index = 0;
        for (auto f : st->fields) {
            auto ftype = f->type;
            auto fleft = new IR::Member(srcInfo, left, f->name);
            const IR::Expression *fright;
            const IR::Type *rightType;
            if (!rightTuple) {
                if (auto si = right->to<IR::StructExpression>()) {
                    auto nf = si->components.getDeclaration<IR::NamedExpression>(f->name);
                    CHECK_NULL(nf);
                    fright = nf->expression;
                } else {
                    fright = new IR::Member(srcInfo, right, f->name);
                }
                rightType = f->type;
            } else {
                fright = tupleElement(srcInfo, right, index);
                rightType = rightTuple->components.at(index);
            }
            index++;
            auto rec = explode(srcInfo, ftype, fleft, rightType, fright);
            result = new IR::LAnd(srcInfo, result, rec);
        }
        return result;
    } else if (auto at = leftType->to<IR::Type_Array>()) {
        auto size = at->getSize();
        const IR::Expression *result = new IR::BoolLiteral(true);
        BUG_CHECK(rightType->is<IR::Type_Array>(), "%1%: comparing stack with %2%", left,
                  rightType);
        for (unsigned i = 0; i < size; i++) {
            auto index = new IR::Constant(i);
            auto lelem = new IR::ArrayIndex(srcInfo, left, index);
            auto relem = new IR::ArrayIndex(srcInfo, right, index);
            auto rec = explode(srcInfo, at->elementType, lelem, at->elementType, relem);
            result = new IR::LAnd(srcInfo, result, rec);
        }
        return result;
    } else if (leftTuple) {
        BUG_CHECK(rightTuple, "%1% vs %2%: unexpected comparison", left, right);
        const IR::Expression *result = new IR::BoolLiteral(true);
        for (size_t index = 0; index < leftTuple->components.size(); index++) {
            auto fleft = tupleElement(srcInfo, left, index);
            auto leftType = leftTuple->components.at(index);
            auto fright = tupleElement(srcInfo, right, index);
            auto rightType = rightTuple->components.at(index);
            auto rec = explode(srcInfo, leftType, fleft, rightType, fright);
            result = new IR::LAnd(srcInfo, result, rec);
        }
        return result;
    } else {
        return new IR::Equ(srcInfo, left, right);
    }
}

const IR::Node *RemoveComplexComparisons::postorder(IR::Operation_Binary *expression) {
    if (!expression->is<IR::Neq>() && !expression->is<IR::Equ>()) return expression;
    auto ltype = typeMap->getType(expression->left, true);
    auto rtype = typeMap->getType(expression->right, true);
    if (!ltype->is<IR::Type_StructLike>() && !ltype->is<IR::Type_Array>() &&
        !ltype->is<IR::Type_BaseList>())
        return expression;
    auto result = explode(expression->srcInfo, ltype, expression->left, rtype, expression->right);
    if (expression->is<IR::Neq>()) result = new IR::LNot(expression->srcInfo, result);
    return result;
}

}  // namespace P4
