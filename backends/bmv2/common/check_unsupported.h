/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_BMV2_COMMON_CHECK_UNSUPPORTED_H_
#define BACKENDS_BMV2_COMMON_CHECK_UNSUPPORTED_H_

#include "frontends/common/options.h"
#include "ir/ir.h"
#include "lower.h"
#include "midend/convertEnums.h"

namespace P4::BMV2 {

class CheckUnsupported : public Inspector {
    P4::TypeMap *typeMap;

 public:
    explicit CheckUnsupported(P4::TypeMap *typeMap) : typeMap(typeMap) { CHECK_NULL(typeMap); }

 private:
    bool preorder(const IR::ArrayIndex *expression) override {
        if (expression->right->is<IR::Constant>()) return false;
        const auto *mem = expression->left->to<IR::Member>();
        if (mem == nullptr) return false;
        if (typeMap->getType(mem->expr, true)->is<IR::Type_Header>())
            error(ErrorType::ERR_UNSUPPORTED,
                  "%1%: BMV2 does not support a non-constant index into an array in a header",
                  expression);
        return false;
    }

    bool preorder(const IR::ForInStatement *fs) override {
        error(ErrorType::ERR_UNSUPPORTED, "%sBMV2 does not support for-in loops", fs->srcInfo);
        return false;
    }

    bool preorder(const IR::Type_Header *h) override {
        for (const IR::StructField *f : h->fields) {
            if (const auto *at = f->type->to<IR::Type_Array>()) {
                if (!at->sizeKnown() || !at->elementType->is<IR::Type_Bits>())
                    error(ErrorType::ERR_UNSUPPORTED, "%sBMV2 does not support arrays in a header",
                          f->srcInfo);
            }
        }
        return false;
    }
};

}  // namespace P4::BMV2

#endif /* BACKENDS_BMV2_COMMON_CHECK_UNSUPPORTED_H_ */
