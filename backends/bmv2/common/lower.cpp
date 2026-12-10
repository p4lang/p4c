// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "lower.h"

#include "backends/bmv2/common/v1model.h"
#include "frontends/p4/coreLibrary.h"
#include "frontends/p4/methodInstance.h"
#include "lib/big_int_util.h"

namespace P4::BMV2 {

/// We make an effort to update the typeMap as we proceed
/// since parent expression trees may need the information
/// when processing in post-order.
const IR::Expression *LowerExpressions::shift(const IR::Operation_Binary *expression) const {
    auto rhs = expression->right;
    auto rhstype = typeMap->getType(rhs, true);
    if (rhstype->is<IR::Type_InfInt>()) {
        auto cst = rhs->checkedTo<IR::Constant>();
        big_int maxShift = Util::shift_left(1, LowerExpressions::maxShiftWidth);
        if (cst->value > maxShift)
            ::P4::error(ErrorType::ERR_OVERLIMIT, "%1%: shift amount limited to %2% on this target",
                        expression, maxShift);
    } else {
        BUG_CHECK(rhstype->is<IR::Type_Bits>(), "%1%: expected a bit<> type", rhstype);
        auto bs = rhstype->to<IR::Type_Bits>();
        if (bs->size > LowerExpressions::maxShiftWidth)
            ::P4::error(ErrorType::ERR_OVERLIMIT,
                        "%1%: shift amount limited to %2% bits on this target", expression,
                        LowerExpressions::maxShiftWidth);
    }
    auto ltype = typeMap->getType(getOriginal(), true);
    typeMap->setType(expression, ltype);
    return expression;
}

const IR::Node *LowerExpressions::postorder(IR::AssignmentStatement *statement) {
    const auto *last = statement->right->to<IR::Member>();
    if (!last || last->member != IR::Type_Array::last) return statement;
    const auto *stack = typeMap->getType(last->expr, true)->to<IR::Type_Array>();
    if (!stack || !stack->elementType->is<IR::Type_Header>()) return statement;

    // BMv2's stack_field operand refers to a field, but assign_header needs a header.
    // Its last_stack_index operator returns count - 1, which wraps for an empty stack.
    const auto src = last->srcInfo;
    auto *index = new IR::Member(src, last->expr, IR::Type_Array::lastIndex);
    auto *inBounds =
        new IR::Lss(src, index, new IR::Constant(IR::Type_Bits::get(32), stack->getSize()));
    auto *error = new IR::Member(src, new IR::TypeNameExpression(IR::Type_Error::error),
                                 P4CoreLibrary::instance().stackOutOfBounds.Id());
    auto *verify =
        new IR::MethodCallStatement(src, new IR::PathExpression(IR::ParserState::verify),
                                    {new IR::Argument(inBounds), new IR::Argument(error)});
    statement->right = new IR::ArrayIndex(src, last->expr, index);
    return new IR::BlockStatement(src, {verify, statement});
}

const IR::Node *LowerExpressions::postorder(IR::Neg *expression) {
    auto type = typeMap->getType(getOriginal(), true);
    auto zero = new IR::Constant(type, 0);
    auto sub = new IR::Sub(expression->srcInfo, zero, expression->expr);
    typeMap->setType(zero, type);
    typeMap->setType(sub, type);
    LOG3("Replaced " << expression << " with " << sub);
    return sub;
}

const IR::Node *LowerExpressions::postorder(IR::Cast *expression) {
    // handle bool <-> bit casts
    auto destType = typeMap->getType(getOriginal(), true);
    auto srcType = typeMap->getType(expression->expr, true);
    if (destType->is<IR::Type_Boolean>() && srcType->is<IR::Type_Bits>()) {
        auto zero = new IR::Constant(srcType, 0);
        auto cmp = new IR::Neq(expression->srcInfo, expression->expr, zero);
        typeMap->setType(cmp, destType);
        typeMap->setType(zero, srcType);
        LOG3("Replaced " << expression << " with " << cmp);
        return cmp;
    } else if (destType->is<IR::Type_Bits>() && srcType->is<IR::Type_Boolean>()) {
        auto one = new IR::Constant(destType, 1);
        auto zero = new IR::Constant(destType, 0);
        auto mux = new IR::Mux(expression->srcInfo, expression->expr, one, zero);
        typeMap->setType(mux, destType);
        typeMap->setType(one, destType);
        typeMap->setType(zero, destType);
        LOG3("Replaced " << expression << " with " << mux);
        return mux;
    } else if (destType->width_bits() < srcType->width_bits()) {
        // explicitly discard un needed bits from src
        auto one = new IR::Constant(srcType, 1);
        auto shift_value = new IR::Constant(IR::Type_InfInt::get(), destType->width_bits());
        auto shl = new IR::Shl(one->srcInfo, one, shift_value);
        auto mask = new IR::Sub(shl->srcInfo, shl, one);
        auto and0 = new IR::BAnd(expression->srcInfo, expression->expr, mask);
        auto cast0 = new IR::Cast(expression->srcInfo, destType, and0);
        typeMap->setType(one, srcType);
        typeMap->setType(shift_value, shift_value->type);
        typeMap->setCompileTimeConstant(shift_value);
        typeMap->setType(shl, srcType);
        typeMap->setType(mask, srcType);
        typeMap->setType(and0, srcType);
        typeMap->setType(cast0, destType);
        LOG3("Replaced " << expression << " with " << cast0);
        return cast0;
    }
    // This may be a new expression
    typeMap->setType(expression, destType);
    return expression;
}

const IR::Node *LowerExpressions::postorder(IR::Expression *expression) {
    // Just update the typeMap incrementally.
    auto orig = getOriginal<IR::Expression>();
    typeMap->cloneExpressionProperties(expression, orig);
    return expression;
}

const IR::Node *LowerExpressions::postorder(IR::Slice *expression) {
    // This is in a RHS expression a[m:l]  ->  (cast)(a >> l)
    int h = expression->getH();
    int l = expression->getL();
    auto e0type = typeMap->getType(expression->e0, true);
    BUG_CHECK(e0type->is<IR::Type_Bits>(), "%1%: expected a bit<> type", e0type);
    const IR::Expression *expr;
    if (l != 0) {
        auto one = new IR::Constant(IR::Type_InfInt::get(), l);
        expr = new IR::Shr(expression->e0->srcInfo, expression->e0, one);
        typeMap->cloneExpressionProperties(one, expression->e2);
        typeMap->setType(expr, e0type);
        typeMap->setType(one, one->type);
    } else {
        expr = expression->e0;
    }

    // Narrowing cast.
    auto type = IR::Type_Bits::get(h - l + 1, e0type->to<IR::Type_Bits>()->isSigned);
    auto result = new IR::Cast(expression->srcInfo, type, expr);
    typeMap->setType(result, type);

    // Signedness conversion.
    if (type->isSigned) {
        type = IR::Type_Bits::get(h - l + 1, false);
        result = new IR::Cast(expression->srcInfo, type, result);
        typeMap->setType(result, type);
    }

    LOG3("Replaced " << expression << " with " << result);
    return result;
}

const IR::Node *LowerExpressions::postorder(IR::Concat *expression) {
    // a ++ b  -> ((cast)a << sizeof(b)) | ((cast)b & mask)
    auto type = typeMap->getType(expression->right, true);
    auto resulttype = typeMap->getType(getOriginal(), true);
    BUG_CHECK(type->is<IR::Type_Bits>(), "%1%: expected a bitstring got a %2%", expression->right,
              type);
    BUG_CHECK(resulttype->is<IR::Type_Bits>(), "%1%: expected a bitstring got a %2%",
              expression->right, type);
    unsigned sizeofb = type->to<IR::Type_Bits>()->size;
    auto cast0 = new IR::Cast(expression->left->srcInfo, resulttype, expression->left);
    // The result has the signedness of the left operand. A P4 cast cannot change both
    // the width and the signedness, so if the right operand's signedness differs from
    // the result's, first convert it to a same-width value with the result's signedness.
    const IR::Expression *right = expression->right;
    bool resultSigned = resulttype->to<IR::Type_Bits>()->isSigned;
    if (type->to<IR::Type_Bits>()->isSigned != resultSigned) {
        auto rtype = IR::Type_Bits::get(sizeofb, resultSigned);
        right = new IR::Cast(expression->right->srcInfo, rtype, right);
        typeMap->setType(right, rtype);
    }
    auto cast1 = new IR::Cast(expression->right->srcInfo, resulttype, right);
    auto sizefb0 = new IR::Constant(IR::Type_InfInt::get(), sizeofb);
    auto sh = new IR::Shl(cast0->srcInfo, cast0, sizefb0);
    big_int m = Util::maskFromSlice(sizeofb - 1, 0);
    auto mask = new IR::Constant(expression->right->srcInfo, resulttype, m, 16);
    auto and0 = new IR::BAnd(expression->right->srcInfo, cast1, mask);
    auto result = new IR::BOr(expression->srcInfo, sh, and0);
    typeMap->setType(cast0, resulttype);
    typeMap->setType(cast1, resulttype);
    typeMap->setType(result, resulttype);
    typeMap->setType(sh, resulttype);
    typeMap->setType(and0, resulttype);
    typeMap->setType(mask, resulttype);
    typeMap->setType(sizefb0, sizefb0->type);
    typeMap->setCompileTimeConstant(sizefb0);
    LOG3("Replaced " << expression << " with " << result);
    return result;
}

/////////////////////////////////////////////////////////////

const IR::Node *RemoveComplexExpressions::postorder(IR::MethodCallExpression *expression) {
    if (expression->arguments->size() == 0) return expression;
    auto mi = P4::MethodInstance::resolve(expression, this, typeMap);
    if (mi->isApply() || mi->is<P4::BuiltInMethod>()) return expression;

    if (auto ef = mi->to<P4::ExternFunction>()) {
        if (ef->method->name == P4V1::V1Model::instance().digest_receiver.name) {
            // Special handling for digest; the semantics on bmv2 is to
            // execute the digest at the very end of the pipeline, and to
            // pass a reference to the fields, so fields can be modified
            // and the latest value is part of the digest.  We want the
            // digest to appear as if it is executed instantly, so we copy
            // the data to temporaries.  This could be a problem for P4-14
            // programs that depend on this semantics, but we hope that no
            // one knew of this feature, since it was not very clearly
            // documented.
            if (expression->arguments->size() != 2) {
                ::P4::error(ErrorType::ERR_EXPECTED, "%1%: expected 2 arguments", expression);
                return expression;
            }
            auto vec = new IR::Vector<IR::Argument>();
            // Digest has two arguments, we have to save the second one.
            // It should be a list expression.
            vec->push_back(expression->arguments->at(0));
            auto arg1 = expression->arguments->at(1)->expression;
            if (auto list = arg1->to<IR::ListExpression>()) {
                auto simplified = simplifyExpressions(&list->components, true);
                arg1 = new IR::ListExpression(arg1->srcInfo, *simplified);
                vec->push_back(new IR::Argument(arg1));
            } else if (auto si = arg1->to<IR::StructExpression>()) {
                auto list = simplifyExpressions(&si->components);
                arg1 = new IR::StructExpression(si->srcInfo, si->structType, si->structType, *list);
                vec->push_back(new IR::Argument(arg1));
            } else {
                auto tmp =
                    new IR::Argument(expression->arguments->at(1)->srcInfo,
                                     createTemporary(expression->arguments->at(1)->expression));
                vec->push_back(tmp);
            }
            expression->arguments = vec;
            return expression;
        }
    }

    auto vec = simplifyExpressions(expression->arguments);
    if (vec != expression->arguments) expression->arguments = vec;
    return expression;
}

}  // namespace P4::BMV2
