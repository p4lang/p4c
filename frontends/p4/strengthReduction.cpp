// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "strengthReduction.h"

#include "frontends/common/options.h"

namespace P4 {

/// @section Helper methods

bool DoStrengthReduction::isOne(const IR::Expression *expr) const {
    auto cst = expr->to<IR::Constant>();
    if (cst == nullptr) return false;
    return cst->value == 1;
}

bool DoStrengthReduction::isZero(const IR::Expression *expr) const {
    if (auto bt = expr->type->to<IR::Type_Bits>()) {
        if (bt->width_bits() == 0) return true;
    }
    auto cst = expr->to<IR::Constant>();
    if (cst == nullptr) return false;
    return cst->value == 0;
}

bool DoStrengthReduction::isTrue(const IR::Expression *expr) const {
    auto cst = expr->to<IR::BoolLiteral>();
    if (cst == nullptr) return false;
    return cst->value;
}

bool DoStrengthReduction::isFalse(const IR::Expression *expr) const {
    auto cst = expr->to<IR::BoolLiteral>();
    if (cst == nullptr) return false;
    return !cst->value;
}

int DoStrengthReduction::isPowerOf2(const IR::Expression *expr) const {
    auto cst = expr->to<IR::Constant>();
    if (cst == nullptr) return -1;
    if (cst->value <= 0) return -1;
    auto log = boost::multiprecision::msb(cst->value);
    if (log != boost::multiprecision::lsb(cst->value)) return -1;
    // Assumes value does not have more than 2 billion bits
    return log;
}

bool DoStrengthReduction::isAllOnes(const IR::Expression *expr) const {
    auto cst = expr->to<IR::Constant>();
    if (cst == nullptr) return false;
    big_int value = cst->value;
    if (value <= 0) return false;
    auto bitcnt = bitcount(value);
    return bitcnt == (unsigned long)(expr->type->width_bits());
}

/// @section Visitor Methods

const IR::Node *DoStrengthReduction::postorder(IR::Cmpl *expr) {
    if (auto a = expr->expr->to<IR::Cmpl>()) return a->expr;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::UPlus *expr) { return expr->expr; }

const IR::Node *DoStrengthReduction::postorder(IR::BAnd *expr) {
    if (isAllOnes(expr->left)) return expr->right;
    if (isAllOnes(expr->right)) return expr->left;
    auto l = expr->left->to<IR::Cmpl>();
    auto r = expr->right->to<IR::Cmpl>();
    if (l && r)
        return new IR::Cmpl(expr->srcInfo, expr->type,
                            new IR::BOr(expr->srcInfo, expr->type, l->expr, r->expr));

    if (hasSideEffects(expr)) return expr;
    if (isZero(expr->left)) return expr->left;
    if (isZero(expr->right)) return expr->right;
    if (expr->left->equiv(*expr->right)) return expr->left;
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::BOr *expr) {
    if (isZero(expr->left)) return expr->right;
    if (isZero(expr->right)) return expr->left;
    auto l = expr->left->to<IR::Cmpl>();
    auto r = expr->right->to<IR::Cmpl>();
    if (l && r)
        return new IR::Cmpl(expr->srcInfo, expr->type,
                            new IR::BAnd(expr->srcInfo, expr->type, l->expr, r->expr));
    if (hasSideEffects(expr)) return expr;
    if (expr->left->equiv(*expr->right)) return expr->left;
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::BXor *expr) {
    if (isZero(expr->left)) return expr->right;
    if (isZero(expr->right)) return expr->left;
    bool cmpl = false;
    if (auto l = expr->left->to<IR::Cmpl>()) {
        expr->left = l->expr;
        cmpl = !cmpl;
    }
    if (auto r = expr->right->to<IR::Cmpl>()) {
        expr->right = r->expr;
        cmpl = !cmpl;
    }
    if (cmpl) return new IR::Cmpl(expr->srcInfo, expr->type, expr);
    if (hasSideEffects(expr)) return expr;
    if (expr->left->equiv(*expr->right) && expr->left->type &&
        !expr->left->type->is<IR::Type_Unknown>())
        // we assume that this type is right
        return new IR::Constant(expr->srcInfo, expr->left->type, 0);
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::LAnd *expr) {
    if (isFalse(expr->left)) return expr->left;
    if (isTrue(expr->left)) return expr->right;
    if (isTrue(expr->right)) return expr->left;
    if (isFalse(expr->right) && !hasSideEffects(expr->left)) return expr->right;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::LOr *expr) {
    if (isFalse(expr->left)) return expr->right;
    if (isTrue(expr->left)) return expr->left;
    if (isFalse(expr->right)) return expr->left;
    if (isTrue(expr->right) && !hasSideEffects(expr->left)) return expr->right;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Equ *expr) {
    // a == true is the same as a
    if (isTrue(expr->left)) return expr->right;
    if (isTrue(expr->right)) return expr->left;
    // a == false is the same as !a
    if (isFalse(expr->left)) return new IR::LNot(expr->srcInfo, expr->type, expr->right);
    if (isFalse(expr->right)) return new IR::LNot(expr->srcInfo, expr->type, expr->left);
    // a == a is true (no float/Nan)
    if (expr->left->equiv(*expr->right) && !hasSideEffects(expr->left))
        return IR::BoolLiteral::get(true);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Neq *expr) {
    // a != true is the same as !a
    if (isTrue(expr->left)) return new IR::LNot(expr->srcInfo, expr->type, expr->right);
    if (isTrue(expr->right)) return new IR::LNot(expr->srcInfo, expr->type, expr->left);
    // a != false is the same as a
    if (isFalse(expr->left)) return expr->right;
    if (isFalse(expr->right)) return expr->left;
    // a != a is false (no float/Nan)
    if (expr->left->equiv(*expr->right) && !hasSideEffects(expr->left))
        return IR::BoolLiteral::get(false);
    return expr;
}

const IR::Node *DoStrengthReduction::relation(IR::Operation_Relation *expr, bool grt, bool eq) {
    if (hasSideEffects(expr)) return expr;
    if (expr->left->equiv(*expr->right)) return IR::BoolLiteral::get(eq);
    if (expr->left->type != expr->right->type) return expr;  // not typechecked (yet?)
    if (auto bt = expr->left->type->to<IR::Type::Bits>()) {
        big_int min_val = 0;
        big_int max_val = (big_int(1) << bt->size) - 1;
        if (bt->isSigned) {
            max_val >>= 1;
            min_val = -(max_val + 1);
        }
        if (auto cst = expr->right->to<IR::Constant>()) {
            if (grt ^ eq) {
                if (cst->value == max_val) return IR::BoolLiteral::get(eq);
            } else {
                if (cst->value == min_val) return IR::BoolLiteral::get(eq);
            }
        } else if (auto cst = expr->left->to<IR::Constant>()) {
            if (grt ^ eq) {
                if (cst->value == min_val) return IR::BoolLiteral::get(eq);
            } else {
                if (cst->value == max_val) return IR::BoolLiteral::get(eq);
            }
        }
    }
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::LNot *expr) {
    if (auto e = expr->expr->to<IR::LNot>()) return e->expr;
    if (auto e = expr->expr->to<IR::Equ>())
        return new IR::Neq(expr->srcInfo, expr->type, e->left, e->right);
    if (auto e = expr->expr->to<IR::Neq>())
        return new IR::Equ(expr->srcInfo, expr->type, e->left, e->right);
    if (auto e = expr->expr->to<IR::Leq>())
        return new IR::Grt(expr->srcInfo, expr->type, e->left, e->right);
    if (auto e = expr->expr->to<IR::Geq>())
        return new IR::Lss(expr->srcInfo, expr->type, e->left, e->right);
    if (auto e = expr->expr->to<IR::Lss>())
        return new IR::Geq(expr->srcInfo, expr->type, e->left, e->right);
    if (auto e = expr->expr->to<IR::Grt>())
        return new IR::Leq(expr->srcInfo, expr->type, e->left, e->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Sub *expr) {
    if (isZero(expr->right)) return expr->left;
    if (isZero(expr->left)) return new IR::Neg(expr->srcInfo, expr->type, expr->right);
    // Replace `a - constant` with `a + (-constant)`
    if (policy->enableSubConstToAddTransform && expr->right->is<IR::Constant>()) {
        auto cst = expr->right->to<IR::Constant>();
        auto neg = new IR::Constant(cst->srcInfo, cst->type, -cst->value, cst->base, true);
        auto result = new IR::Add(expr->srcInfo, expr->type, expr->left, neg);
        return result;
    }
    if (hasSideEffects(expr)) return expr;
    if (expr->left->equiv(*expr->right) && expr->left->type &&
        !expr->left->type->is<IR::Type_Unknown>())
        return new IR::Constant(expr->srcInfo, expr->left->type, 0);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::SubSat *expr) {
    if (isZero(expr->right)) return expr->left;
    if (hasSideEffects(expr)) return expr;
    auto *type = expr->type->to<IR::Type::Bits>();
    if (isZero(expr->left) && type && !type->isSigned) return expr->left;
    if (expr->left->equiv(*expr->right) && expr->left->type &&
        !expr->left->type->is<IR::Type_Unknown>())
        return new IR::Constant(expr->srcInfo, expr->left->type, 0);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Add *expr) {
    if (isZero(expr->right)) return expr->left;
    if (isZero(expr->left)) return expr->right;
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::AddSat *expr) {
    if (isZero(expr->right)) return expr->left;
    if (isZero(expr->left)) return expr->right;
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Shl *expr) {
    if (isZero(expr->right)) return expr->left;
    if (const auto *sh2 = expr->left->to<IR::Shl>()) {
        if (sh2->right->type->is<IR::Type_InfInt>() && expr->right->type->is<IR::Type_InfInt>()) {
            // (a << b) << c is a << (b + c)
            auto *result =
                new IR::Shl(expr->srcInfo, sh2->left->type, sh2->left,
                            new IR::Add(expr->srcInfo, sh2->right->type, sh2->right, expr->right));
            LOG3("Replace " << expr << " with " << result);
            return result;
        }
    }

    if (!hasSideEffects(expr->right) && isZero(expr->left)) return expr->left;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Shr *expr) {
    if (isZero(expr->right)) return expr->left;
    if (auto sh2 = expr->left->to<IR::Shr>()) {
        if (sh2->right->type->is<IR::Type_InfInt>() && expr->right->type->is<IR::Type_InfInt>()) {
            // (a >> b) >> c is a >> (b + c)
            auto *result =
                new IR::Shr(expr->srcInfo, sh2->left->type, sh2->left,
                            new IR::Add(expr->srcInfo, sh2->right->type, sh2->right, expr->right));
            LOG3("Replace " << expr << " with " << result);
            return result;
        }
    }
    if (!hasSideEffects(expr->right) && isZero(expr->left)) return expr->left;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Mul *expr) {
    if (isOne(expr->left)) return expr->right;
    if (isOne(expr->right)) return expr->left;
    auto exp = isPowerOf2(expr->left);
    if (exp >= 0) {
        auto amt = new IR::Constant(expr->left->srcInfo, exp);
        auto sh = new IR::Shl(expr->srcInfo, expr->type, expr->right, amt);
        return sh;
    }
    exp = isPowerOf2(expr->right);
    if (exp >= 0) {
        auto amt = new IR::Constant(expr->right->srcInfo, exp);
        auto sh = new IR::Shl(expr->srcInfo, expr->type, expr->left, amt);
        return sh;
    }
    if (hasSideEffects(expr)) return expr;
    if (isZero(expr->left)) return expr->left;
    if (isZero(expr->right)) return expr->right;
    if (expr->left->is<IR::Constant>()) std::swap(expr->left, expr->right);
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Div *expr) {
    if (isZero(expr->right)) {
        ::P4::error(ErrorType::ERR_EXPRESSION, "%1%: Division by zero", expr);
        return expr;
    }
    if (isOne(expr->right)) return expr->left;
    auto exp = isPowerOf2(expr->right);
    if (exp >= 0) {
        auto amt = new IR::Constant(expr->right->srcInfo, exp);
        auto sh = new IR::Shr(expr->srcInfo, expr->type, expr->left, amt);
        return sh;
    }
    if (isZero(expr->left) && !hasSideEffects(expr->right)) return expr->left;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Mod *expr) {
    if (isZero(expr->right)) {
        ::P4::error(ErrorType::ERR_EXPRESSION, "%1%: Modulo by zero", expr);
        return expr;
    }
    if (isZero(expr->left) && !hasSideEffects(expr->right)) return expr->left;
    // A mask cannot replace % on int values, since & is not defined on int.
    if (expr->type->is<IR::Type_InfInt>()) return expr;
    auto exp = isPowerOf2(expr->right);
    if (exp >= 0) {
        big_int mask = 1;
        mask = (mask << exp) - 1;
        auto amt =
            new IR::Constant(expr->right->srcInfo, expr->right->to<IR::Constant>()->type, mask);
        auto sh = new IR::BAnd(expr->srcInfo, expr->type, expr->left, amt);
        return sh;
    }
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Range *range) {
    // For-in-loops do not currently see integer constants as
    // singleton sets, so this optimization should not be performed
    // in this context (see: https://github.com/p4lang/p4c/pull/5500)
    if (getParent<IR::ForInStatement>()) return range;
    // Range a..a is the same as a
    if (auto c0 = range->left->to<IR::Constant>()) {
        if (auto c1 = range->right->to<IR::Constant>()) {
            if (c0->value == c1->value) return c0;
        }
    }
    return range;
}

const IR::Node *DoStrengthReduction::postorder(IR::Mask *mask) {
    // a &&& 0xFFFF = a
    if (isAllOnes(mask->right)) {
        return mask->left;
    }
    return mask;
}

const IR::Node *DoStrengthReduction::postorder(IR::Mux *expr) {
    if (isTrue(expr->e1) && isFalse(expr->e2))
        return expr->e0;
    else if (isFalse(expr->e1) && isTrue(expr->e2))
        return new IR::LNot(expr->srcInfo, expr->type, expr->e0);
    else if (const auto *lnot = expr->e0->to<IR::LNot>()) {
        expr->e0 = lnot->expr;
        const auto *tmp = expr->e1;
        expr->e1 = expr->e2;
        expr->e2 = tmp;
        return expr;
    } else if (!hasSideEffects(expr) && expr->e1->equiv(*expr->e2))
        return expr->e1;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Concat *expr) {
    if (auto bt = expr->left->type->to<IR::Type_Bits>())
        if (bt->width_bits() == 0) return expr->right;
    if (auto bt = expr->right->type->to<IR::Type_Bits>())
        if (bt->width_bits() == 0) return expr->left;
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::ArrayIndex *expr) {
    if (auto ae = expr->left->to<IR::ArrayExpression>()) {
        if (auto cst = expr->right->to<IR::Constant>()) {
            auto index = cst->asInt();
            if (index < 0 || static_cast<size_t>(index) >= ae->components.size()) {
                ::P4::error(ErrorType::ERR_EXPRESSION, "%1%: Index %2% out of bounds", index, expr);
                return expr;
            }
            return ae->components.at(index);
        }
    }
    if (auto list = expr->left->to<IR::ListExpression>()) {
        // The type checker has already checked that the index is in range.
        auto cst = expr->right->to<IR::Constant>();
        if (cst && !hasSideEffects(list)) return list->components.at(cst->asInt());
    }
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Slice *expr) {
    int shift_amt = 0;
    const IR::Expression *shift_of = nullptr;
    if (auto sh = expr->e0->to<IR::Shr>()) {
        if (auto k = sh->right->to<IR::Constant>()) {
            shift_amt = k->asInt();
            shift_of = sh->left;
        }
    }
    if (auto sh = expr->e0->to<IR::Shl>()) {
        if (auto k = sh->right->to<IR::Constant>()) {
            shift_amt = -k->asInt();
            shift_of = sh->left;
        }
    }
    if (shift_of) {
        if (!shift_of->type->is<IR::Type_Bits>()) return expr;
        if (shift_of->type->to<IR::Type_Bits>()->isSigned && expr->e0->is<IR::Shr>()) return expr;
        int hi = expr->getH();
        int lo = expr->getL();
        if (lo + shift_amt >= 0 && hi + shift_amt < shift_of->type->width_bits()) {
            expr->e0 = shift_of;
            expr->e1 = new IR::Constant(hi + shift_amt);
            expr->e2 = new IR::Constant(lo + shift_amt);
        }
        if (hi + shift_amt < 0) {
            if (!hasSideEffects(shift_of))
                return new IR::Constant(expr->srcInfo, IR::Type_Bits::get(hi - lo + 1), 0);
            // TODO: here we could promote the side-effect into a
            // separate statement.  and still return the constant.
            // But for now we only produce expressions.
            return expr;
        }
        if (lo + shift_amt < 0) {
            expr->e0 = shift_of;
            expr->e1 = new IR::Constant(hi + shift_amt);
            expr->e2 = new IR::Constant(0);
            return new IR::Concat(
                expr->srcInfo, expr->type, expr,
                new IR::Constant(expr->srcInfo, IR::Type_Bits::get(-(lo + shift_amt)), 0));
        }
    }

    while (auto cat = expr->e0->to<IR::Concat>()) {
        unsigned rwidth = cat->right->type->width_bits();
        if (expr->getL() >= rwidth) {
            if (!hasSideEffects(cat->right)) {
                expr->e0 = cat->left;
                expr->e1 = new IR::Constant(expr->getH() - rwidth);
                expr->e2 = new IR::Constant(expr->getL() - rwidth);
            } else {
                break;
            }
        } else if (expr->getH() < rwidth) {
            if (!hasSideEffects(cat->left))
                expr->e0 = cat->right;
            else
                break;
        } else {
            return new IR::Concat(
                expr->srcInfo, expr->type,
                // type of slice is calculated by its constructor
                new IR::Slice(cat->left->srcInfo, cat->left, expr->getH() - rwidth, 0),
                new IR::Slice(cat->right->srcInfo, cat->right, rwidth - 1, expr->getL()));
        }
    }

    while (auto cast = expr->e0->to<IR::Cast>()) {
        if (auto tb = cast->expr->type->to<IR::Type_Bits>()) {
            if (expr->getH() < size_t(tb->width_bits())) {
                expr->e0 = cast->expr;
            } else {
                break;
            }
        } else {
            // Cast from a different type.
            break;
        }
    }

    // out-of-bound error has been caught in type checking
    if (auto sl = expr->e0->to<IR::Slice>()) {
        int delta = sl->getL();
        expr->e0 = sl->e0;
        if (delta != 0) {
            expr->e1 = new IR::Constant(expr->getH() + delta);
            expr->e2 = new IR::Constant(expr->getL() + delta);
        }
    }

    auto slice_width = expr->getH() - expr->getL() + 1;
    if (slice_width == (unsigned)expr->e0->type->width_bits() && !hasSideEffects(expr->e1)) {
        // A slice implies a cast to unsigned; have to be careful not
        // to lose those.
        if (auto type = expr->e0->type->to<IR::Type_Bits>()) {
            if (type->isSigned) return new IR::Cast(expr->srcInfo, expr->type, expr->e0);
        }
        return expr->e0;
    }

    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::PlusSlice *expr) {
    if (auto width = expr->e2->to<IR::Constant>()) {
        if (width->value == 0) {
            // A zero width slice is the single value of type bit<0>. Slice cannot
            // represent it: getH() would be one below getL().
            if (!hasSideEffects(expr))
                return new IR::Constant(expr->srcInfo, IR::Type_Bits::get(0), 0);
            // Side effect ordering hoists the calls, a later pass folds it.
            return expr;
        }
    }
    if (expr->e1->is<IR::Constant>() && expr->e2->is<IR::Constant>()) {
        auto *rv = new IR::Slice(expr->srcInfo, expr->e0, expr->getH(), expr->getL());
        return postorder(rv);
    }
    if (policy->enablePlusSliceToShiftTransform) {
        if (isWrite()) return expr;

        auto *width = expr->e2->checkedTo<IR::Constant>();
        if (width->value == 0) return expr;

        const IR::Expression *source = expr->e0;
        if (!source->type->is<IR::Type_Bits>()) return expr;
        auto *shift = new IR::Shr(expr->srcInfo, source->type, source, expr->e1);
        return new IR::Slice(expr->srcInfo, shift, width->asInt() - 1, 0);
    }
    if (auto sh = expr->e0->to<IR::Shr>()) {
        if (!sh->left->type->is<IR::Type_Bits>()) return expr;
        if (sh->left->type->to<IR::Type_Bits>()->isSigned) return expr;

        if (auto *k = sh->right->to<IR::Constant>(); k && k->value == 0) {
            expr->e0 = sh->left;
            return expr;
        }

        auto unsignedBitWidth = [](const IR::Expression *e) -> int {
            if (auto *tb = e->type->to<IR::Type_Bits>()) {
                return tb->isSigned ? -1 : tb->size;
            }
            if (e->type->is<IR::Type_InfInt>()) {
                if (auto *k = e->to<IR::Constant>(); k && k->value >= 0) {
                    return k->value == 0
                               ? 1
                               : static_cast<int>(boost::multiprecision::msb(k->value)) + 1;
                }
            }
            return -1;
        };

        int w1 = unsignedBitWidth(expr->e1);
        int w2 = unsignedBitWidth(sh->right);
        if (w1 < 0 || w2 < 0) return expr;

        int maxWidth = std::max(w1, w2);
        if (maxWidth >= P4CContext::getConfig().maximumWidthSupported()) return expr;

        // Widen both operands to max(w1, w2) + 1 bits so the sum is well-typed
        // even when widths differ and cannot wrap around to a smaller offset.
        // Preserve left-to-right evaluation order: `sh` is evaluated before `idx`.
        auto *sumType = IR::Type_Bits::get(maxWidth + 1);
        const IR::Expression *shiftAmt = sh->right;
        const IR::Expression *sliceIdx = expr->e1;
        if (shiftAmt->type != sumType)
            shiftAmt = new IR::Cast(shiftAmt->srcInfo, sumType, shiftAmt);
        if (sliceIdx->type != sumType)
            sliceIdx = new IR::Cast(sliceIdx->srcInfo, sumType, sliceIdx);
        expr->e0 = sh->left;
        expr->e1 = new IR::Add(sh->srcInfo, sumType, shiftAmt, sliceIdx);
    }
    // Keep left shifts: the slice may include zero-filled bits, which cannot be
    // represented by subtracting the shift amount from an unsigned offset.
    return expr;
}

const IR::Node *DoStrengthReduction::postorder(IR::Cast *cast) {
    if (!policy->enableNarrowingCastToSliceTransform) return cast;

    CHECK_NULL(typeMap);
    int castWidth = typeMap->widthBits(cast->destType, cast, /* max */ true);
    int castExprWidth = typeMap->widthBits(cast->expr->type, cast, /* max */ true);

    // TypeMap::widthBits(...) emits an error and returns -1 if width cannot be
    // calculated for the type. Emit the original cast in this case and let the
    // caller code bail out.
    if (castWidth == -1 || castExprWidth == -1) return cast;

    if (castWidth >= castExprWidth) return cast;

    // Replace narrowing casts with slices.
    return new IR::Slice(cast->expr, castWidth - 1, 0);
}

}  // namespace P4
