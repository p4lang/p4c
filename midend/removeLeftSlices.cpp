// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "removeLeftSlices.h"

namespace P4 {

const IR::Node *DoRemoveLeftSlices::postorder(IR::AssignmentStatement *stat) {
    if (!stat->left->is<IR::Slice>()) return stat;
    auto ls = stat->left->to<IR::Slice>();
    int h = ls->getH();
    int l = ls->getL();
    big_int m = Util::maskFromSlice(h, l);
    auto type = typeMap->getType(ls->e0, true);
    auto right = stat->right;

    // Handle a[m:l] = e;  ->  a = (a & ~mask) | (((cast)e << l) & mask);
    // For signed targets, perform the read-modify-write on the unsigned bit
    // representation so widening `e` does not change both width and signedness
    // in a single cast, and mask constants cannot overflow the signed range.
    if (auto *tb = type->to<IR::Type_Bits>(); tb && tb->isSigned) {
        auto *unsignedType = IR::Type_Bits::get(tb->size, false);
        auto *mask = new IR::Constant(ls->srcInfo, unsignedType, m, 16);
        auto *lhsUnsigned = new IR::Cast(ls->srcInfo, unsignedType, ls->e0);
        auto *cmpl = new IR::Cmpl(ls->srcInfo, mask);
        auto *and1 = new IR::BAnd(ls->srcInfo, lhsUnsigned, cmpl);

        const IR::Expression *rhsCast = right;
        if (rhsCast->type != unsignedType)
            rhsCast = new IR::Cast(rhsCast->srcInfo, unsignedType, rhsCast);
        auto *sh = new IR::Shl(rhsCast->srcInfo, rhsCast, new IR::Constant(l));
        auto *and2 = new IR::BAnd(rhsCast->srcInfo, sh, mask);
        auto *rhsUnsigned = new IR::BOr(rhsCast->srcInfo, and1, and2);
        auto *rhs = new IR::Cast(stat->srcInfo, type, rhsUnsigned);
        auto *result = new IR::AssignmentStatement(stat->srcInfo, ls->e0, rhs);
        LOG1("Replaced " << stat << " with " << result);
        return result;
    }

    auto mask = new IR::Constant(ls->srcInfo, type, m, 16);
    auto cmpl = new IR::Cmpl(ls->srcInfo, mask);
    auto and1 = new IR::BAnd(ls->srcInfo, ls->e0, cmpl);

    auto cast = new IR::Cast(right->srcInfo, type, right);
    auto sh = new IR::Shl(right->srcInfo, cast, new IR::Constant(l));
    auto and2 = new IR::BAnd(right->srcInfo, sh, mask);
    auto rhs = new IR::BOr(right->srcInfo, and1, and2);
    auto result = new IR::AssignmentStatement(stat->srcInfo, ls->e0, rhs);
    LOG1("Replaced " << stat << " with " << result);
    return result;
}

}  // namespace P4
