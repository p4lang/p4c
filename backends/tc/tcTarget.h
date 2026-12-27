/*
 * Copyright (C) 2023 Intel Corporation
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-FileCopyrightText: 2013-present Barefoot Networks, Inc.
 * SPDX-FileCopyrightText: 2023 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_TC_TCTARGET_H_
#define BACKENDS_TC_TCTARGET_H_

#include <set>

#include "backends/ebpf/target.h"

namespace P4::TC {

using namespace P4::literals;

/// True when a bit width fits a primitive TC scalar (u8, u16, u32 or u64);
/// all other widths are held as byte arrays. The scalar type, the target's
/// emission checks and the cacheable-local check share this predicate.
inline bool isPrimitiveByteAlignedWidth(unsigned width) {
    return width <= 16 || (width > 24 && width <= 32) || (width > 56 && width <= 64);
}

class P4TCTarget : public EBPF::KernelSamplesTarget {
 public:
    explicit P4TCTarget(bool emitTrace) : KernelSamplesTarget(emitTrace, "P4TC"_cs) {}

    static cstring getByteOrderFromAnnotation(const IR::IAnnotated *node) {
        if (const auto *anno = node->getAnnotation("tc_type"_cs)) {
            cstring value = anno->getExpr().at(0)->checkedTo<IR::StringLiteral>()->value;
            if (value == "macaddr" || value == "ipv4" || value == "ipv6" || value == "be16" ||
                value == "be32" || value == "be64") {
                return "NETWORK"_cs;
            }
        }
        return "HOST"_cs;
    }

    cstring getByteOrder(P4::TypeMap *typeMap, const IR::P4Action *action,
                         const IR::Expression *exp) const {
        if (auto mem = exp->to<IR::Member>()) {
            auto type = typeMap->getType(mem->expr, true);
            if (type->is<IR::Type_StructLike>()) {
                auto field = type->to<IR::Type_StructLike>()->getField(mem->member);
                return getByteOrderFromAnnotation(field);
            }
        } else if (action) {
            auto paramList = action->getParameters();
            if (paramList != nullptr && !paramList->empty()) {
                for (auto param : paramList->parameters) {
                    if (param->name.originalName == exp->toString()) {
                        return getByteOrderFromAnnotation(param);
                    }
                }
            }
        }
        return "HOST"_cs;
    }

    bool isPrimitiveByteAligned(int width) const {
        return isPrimitiveByteAlignedWidth(static_cast<unsigned>(width));
    }

    /// Wide value/assignment helper widths the generated code needs.  Code
    /// generation records them on the target; the width scanner emits the
    /// struct internal_bit_N, loadfrom_N() and assign_N() helpers before the
    /// generated sources are written.
    void requireWideValue(unsigned bits) const { wideValues.insert(bits); }
    void requireWideAssign(unsigned bits) const { wideAssigns.insert(bits); }
    const std::set<unsigned> &requiredWideValues() const { return wideValues; }
    const std::set<unsigned> &requiredWideAssigns() const { return wideAssigns; }

 private:
    mutable std::set<unsigned> wideValues;
    mutable std::set<unsigned> wideAssigns;
};

}  // namespace P4::TC

#endif /* BACKENDS_TC_TCTARGET_H_ */
