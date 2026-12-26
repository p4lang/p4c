/*
 * Copyright 2022 VMware, Inc.
 * SPDX-FileCopyrightText: 2022 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_VALIDATEVALUESETS_H_
#define FRONTENDS_P4_VALIDATEVALUESETS_H_

#include "frontends/p4/typeMap.h"
#include "ir/ir.h"
#include "lib/error.h"

namespace P4 {

/**
 * Checks that the size of a value set is a constant and is not negative.
 */
class ValidateValueSets final : public Inspector {
 public:
    ValidateValueSets() { setName("ValidateValueSets"); }
    void postorder(const IR::P4ValueSet *valueSet) override {
        const auto *size = valueSet->size->to<IR::Constant>();
        if (size == nullptr) {
            ::P4::error(ErrorType::ERR_EXPECTED, "%1%: value_set size must be constant",
                        valueSet->size);
        } else if (size->value < 0) {
            ::P4::error(ErrorType::ERR_INVALID, "%1%: value_set size must not be negative", size);
        }
    }
};

}  // namespace P4

#endif /* FRONTENDS_P4_VALIDATEVALUESETS_H_ */
