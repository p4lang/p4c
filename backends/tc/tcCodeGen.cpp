// Copyright (C) 2023 Intel Corporation
// Copyright 2013-present Barefoot Networks, Inc.
// Copyright 2026 Mojatatu Networks
//
// SPDX-FileCopyrightText: 2013-present Barefoot Networks, Inc.
// SPDX-FileCopyrightText: 2023 Intel Corporation
// SPDX-FileCopyrightText: 2026 Mojatatu Networks
//
// SPDX-License-Identifier: Apache-2.0

#include "tcCodeGen.h"

#include "backends/ebpf/ebpfObject.h"
#include "backends/ebpf/ebpfType.h"
#include "backends/ebpf/target.h"
#include "tcTarget.h"

namespace P4::TC {

void PnaCodeGenInspector::emitAndConvertByteOrder(const IR::Expression *expr, cstring byte_order) {
    auto ftype = typeMap->getType(expr);
    auto et = EBPF::EBPFTypeFactory::instance->create(ftype);
    unsigned widthToEmit = dynamic_cast<EBPF::IHasWidth *>(et)->widthInBits();
    cstring emit = cstring::empty;
    unsigned loadSize = 64;
    if (widthToEmit <= 16) {
        emit = byte_order == "HOST" ? "bpf_ntohs"_cs : "bpf_htons"_cs;
        loadSize = 16;
    } else if (widthToEmit <= 32) {
        emit = byte_order == "HOST" ? "bpf_ntohl"_cs : "bpf_htonl"_cs;
        loadSize = 32;
    } else if (widthToEmit <= 64) {
        emit = byte_order == "HOST" ? "ntohll"_cs : "bpf_cpu_to_be64"_cs;
        loadSize = 64;
    } else {
        loadSize = widthToEmit;
    }
    unsigned shift = loadSize - widthToEmit;
    builder->appendFormat("%v(", emit);
    if (shift != 0) {
        builder->append("(u64)(");
        getBitAlignment(expr);
        builder->appendFormat(") << %d", shift);
    } else {
        getBitAlignment(expr);
    }
    builder->append(")");
}

void PnaCodeGenInspector::emitTCLarge(const IR::Operation_Binary *b, unsigned int width) {
    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "%1%: Don't yet handle %1% on %2%-bit values",
                b->getStringOp(), width);
}

bool PnaCodeGenInspector::emitTCUnsignedArithmetic(const IR::Operation_Binary *b) {
    if (!b->is<IR::Add>() && !b->is<IR::Sub>() && !b->is<IR::Mul>()) return false;
    auto type = typeMap->getType(b)->to<IR::Type_Bits>();
    if (type == nullptr || type->isSigned || type->size > 64) return false;

    // Unsigned C arithmetic avoids integer-promotion overflow. Truncate each
    // result before a surrounding cast or comparison can observe the carry.
    auto target = dynamic_cast<const P4TCTarget *>(builder->target);
    int prec = expressionPrecedence;
    expressionPrecedence = DBPrint::Prec_Low;
    builder->append("(((u64)(");
    auto emitOperand = [&](const IR::Expression *operand) {
        if (auto constant = operand->to<IR::Constant>()) {
            builder->append(Util::toString(constant->value, 0, false, constant->base));
            builder->append("ULL");
        } else if (target->getByteOrder(typeMap, findContext<IR::P4Action>(), operand) ==
                   "NETWORK") {
            emitAndConvertByteOrder(operand, "HOST"_cs);
        } else {
            getBitAlignment(operand);
        }
    };
    emitOperand(b->left);
    builder->append(") ");
    builder->append(b->getStringOp());
    builder->append(" (u64)(");
    emitOperand(b->right);
    builder->append("))");
    if (type->size < 64) builder->appendFormat(" & %lluULL", (1ULL << type->size) - 1);
    builder->append(")");
    expressionPrecedence = prec;
    return true;
}

void PnaCodeGenInspector::emitTCBinaryOperation(const IR::Operation_Binary *b) {
    const IR::Expression *lexpr = b->left;
    const IR::Expression *rexpr = b->right;
    cstring stringop = b->getStringOp();
    auto type = typeMap->getType(b);
    auto width = dynamic_cast<EBPF::IHasWidth *>(
                     EBPF::EBPFTypeFactory::instance->create(typeMap->getType(b)))
                     ->widthInBits();
    if (!type->is<EBPF::EBPFBoolType>() && (width > 64)) {
        emitTCLarge(b, width);
        return;
    }
    auto action = findContext<IR::P4Action>();
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    cstring lByteOrder = "HOST"_cs, rByteOrder = "HOST"_cs;
    if (lexpr) lByteOrder = tcTarget->getByteOrder(typeMap, action, lexpr);
    if (rexpr) rByteOrder = tcTarget->getByteOrder(typeMap, action, rexpr);
    if ((width <= 8) || (lByteOrder == "HOST"))
        visit(lexpr);
    else
        emitAndConvertByteOrder(lexpr, "NETWORK"_cs);
    builder->spc();
    builder->append(stringop);
    builder->spc();
    if ((width <= 8) || (rByteOrder == "HOST"))
        visit(rexpr);
    else
        emitAndConvertByteOrder(rexpr, "NETWORK"_cs);
}

void PnaCodeGenInspector::requireWideValue(unsigned bits) {
    if (auto *tcTarget = dynamic_cast<const P4TCTarget *>(builder->target))
        tcTarget->requireWideValue(bits);
}

void PnaCodeGenInspector::requireWideAssign(unsigned bits) {
    if (auto *tcTarget = dynamic_cast<const P4TCTarget *>(builder->target))
        tcTarget->requireWideAssign(bits);
}

void PnaCodeGenInspector::emitTCAssignmentEndianessConversion(const IR::Type *ltype,
                                                              const IR::Expression *lexpr,
                                                              const IR::Expression *rexpr,
                                                              cstring lpath,
                                                              const IR::Parameter *lparam) {
    bool needsBitAlignment = storeBitAlignment(ltype, lexpr, lpath);
    /* A destination wider than 64 bits is held as a byte array, so it cannot
     * take an assignment; assign_*() copies the read-out value into it. */
    unsigned int destBits = 0;
    if (ltype != nullptr) {
        if (auto destType = EBPF::EBPFTypeFactory::instance->create(ltype)) {
            if (auto destScalar = destType->to<EBPF::EBPFScalarType>())
                destBits = destScalar->implementationWidthInBits();
        }
    }
    bool assignWide = destBits > 64;
    if (assignWide) {
        requireWideValue(destBits);
        requireWideAssign(destBits);
        builder->appendFormat("assign_%u(&", destBits);
        if (lexpr != nullptr) {
            visit(lexpr);
        } else {
            builder->append(lpath);
        }
        builder->append("[0], ");
    } else if (!needsBitAlignment) {
        if (lexpr != nullptr) {
            visit(lexpr);
        } else {
            builder->append(lpath);
        }
        builder->append(" = ");
    }
    auto action = findContext<IR::P4Action>();
    auto b = dynamic_cast<const P4TCTarget *>(builder->target);
    cstring lByteOrder = "HOST"_cs, rByteOrder = "HOST"_cs;
    if (lexpr) {
        lByteOrder = b->getByteOrder(typeMap, action, lexpr);
    } else if (lparam) {
        lByteOrder = b->getByteOrderFromAnnotation(lparam);
    }
    if (rexpr) {
        rByteOrder = b->getByteOrder(typeMap, action, rexpr);
    }
    auto ftype = typeMap->getType(rexpr);
    auto et = EBPF::EBPFTypeFactory::instance->create(ftype);
    unsigned width = dynamic_cast<EBPF::IHasWidth *>(et)->widthInBits();
    if (width <= 8) {
        visit(rexpr);
    } else if (lByteOrder == rByteOrder) {
        getBitAlignment(rexpr);
    } else if (rByteOrder == "NETWORK") {
        // If left side of assignment is not annotated field i.e host endian and right expression
        // is annotated field i.e network endian, we need to convert rexp to host order.
        // Example -
        //     select_0 = hdr.ipv4.diffserv
        //     select_0 = bntoh(hdr.ipv4.diffserv)
        //
        emitAndConvertByteOrder(rexpr, "HOST"_cs);
    } else if (lByteOrder == "NETWORK") {
        // If left side of assignment is annotated field i.e network endian, we need to convert
        // right expression to network order.
        // Example -
        //     hdr.opv4.diffserv = 0x1;
        //     hdr.opv4.diffserv = bhton(0x1)
        //
        emitAndConvertByteOrder(rexpr, "NETWORK"_cs);
    }
    if (needsBitAlignment) {
        builder->append("))");
    } else if (assignWide) {
        builder->append(")");
    }
}

bool PnaCodeGenInspector::storeBitAlignment(const IR::Type *ltype, const IR::Expression *lexpr,
                                            cstring lpath) {
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    if (lexpr != nullptr) {
        if (!(lexpr->is<IR::Member>() || lexpr->is<IR::PathExpression>())) {
            return false;
        }
    }
    auto ebpfType = EBPF::EBPFTypeFactory::instance->create(ltype);
    EBPF::EBPFScalarType *scalar = nullptr;
    if (ebpfType->is<EBPF::EBPFScalarType>()) {
        scalar = ebpfType->to<EBPF::EBPFScalarType>();
        unsigned int bits = scalar->implementationWidthInBits();
        bool primitive = tcTarget->isPrimitiveByteAligned(bits);
        if (primitive || bits > 64) {
            return false;
        } else {
            builder->appendFormat("%v((u8 *)&",
                                  (bits < 32) ? "storePrimitive32"_cs : "storePrimitive64"_cs);
            if (lexpr != nullptr) {
                visit(lexpr);
            } else {
                builder->append(lpath);
            }
            builder->appendFormat(", %d, (", bits);
            return true;
        }
    }
    return false;
}

void PnaCodeGenInspector::getBitAlignment(const IR::Expression *expression) {
    if (expression->is<IR::Member>() || expression->is<IR::PathExpression>()) {
        auto ftype = typeMap->getType(expression);
        if (!ftype) {
            visit(expression);
            return;
        }
        auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
        auto ebpfType = EBPF::EBPFTypeFactory::instance->create(ftype);
        EBPF::EBPFScalarType *scalar = nullptr;
        if (ebpfType->is<EBPF::EBPFScalarType>()) {
            scalar = ebpfType->to<EBPF::EBPFScalarType>();
            unsigned int bits = scalar->implementationWidthInBits();
            bool primitive = tcTarget->isPrimitiveByteAligned(bits);
            if (bits <= 64) {
                if (!primitive) {
                    builder->appendFormat("%v((u8 *)",
                                          (bits < 32) ? "getPrimitive32"_cs : "getPrimitive64"_cs);
                    visit(expression);
                    builder->appendFormat(", %d)", bits);
                    return;
                }
            } else {
                requireWideValue(bits);
                builder->appendFormat("loadfrom_%u(&", bits);
                visit(expression);
                builder->append("[0])");
                return;
            }
        }
    }
    visit(expression);
}

}  // namespace P4::TC
