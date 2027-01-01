/*
 * Copyright (C) 2023 Intel Corporation
 * Copyright 2013-present Barefoot Networks, Inc.
 * Copyright 2026 Mojatatu Networks
 *
 * SPDX-FileCopyrightText: 2013-present Barefoot Networks, Inc.
 * SPDX-FileCopyrightText: 2023 Intel Corporation
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_TC_TCCODEGEN_H_
#define BACKENDS_TC_TCCODEGEN_H_

#include "backends/ebpf/codeGen.h"

namespace P4::TC {

using namespace P4::literals;

/// C code generation shared by the TC translators. The generic eBPF code
/// generator has hooks for the parts of the emitted code that depend on the
/// target ABI; this class implements them for the TC target.
class PnaCodeGenInspector : public virtual EBPF::CodeGenInspector {
 public:
    PnaCodeGenInspector(P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : EBPF::CodeGenInspector(refMap, typeMap) {}

    bool emitBinaryOperationAsWhole(const IR::Operation_Binary *b) override {
        return emitTCUnsignedArithmetic(b);
    }
    void emitBinaryOperationOperands(const IR::Operation_Binary *b) override {
        emitTCBinaryOperation(b);
    }
    void emitScalarComparisonOperands(const IR::Operation_Relation *b) override {
        emitTCBinaryOperation(b);
    }
    void emitMemcmpComparisonOperands(const IR::Operation_Relation *b) override {
        emitTCBinaryOperation(b);
    }

    void emitAndConvertByteOrder(const IR::Expression *expr, cstring byte_order);
    void emitTCBinaryOperation(const IR::Operation_Binary *);
    bool emitTCUnsignedArithmetic(const IR::Operation_Binary *);
    void emitTCAssignmentEndianessConversion(const IR::Type *ltype, const IR::Expression *lexpr,
                                             const IR::Expression *rexpr, cstring lpath,
                                             const IR::Parameter *lparam = nullptr);
    /// Record wide helper widths the emitted code calls.
    void requireWideValue(unsigned bits);
    void requireWideAssign(unsigned bits);
    void getBitAlignment(const IR::Expression *expression);
    bool storeBitAlignment(const IR::Type *ltype, const IR::Expression *lexpr, cstring lpath);
    void emitTCLarge(const IR::Operation_Binary *, unsigned int);  // catchall
};

}  // namespace P4::TC

#endif /* BACKENDS_TC_TCCODEGEN_H_ */
