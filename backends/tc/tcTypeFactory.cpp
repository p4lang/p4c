// SPDX-FileCopyrightText: 2026 Mojatatu Networks
//
// SPDX-License-Identifier: Apache-2.0

#include "tcTypeFactory.h"

#include "tcTarget.h"

namespace P4::TC {

EBPF::EBPFScalarType *TCTypeFactory::createScalar(const IR::Type_Bits *bits) {
    return new TCScalarType(bits);
}

void TCScalarType::emit(EBPF::CodeBuilder *builder) {
    if (!isSigned || !EBPF::EBPFScalarType::generatesScalar(width)) {
        EBPF::EBPFScalarType::emit(builder);
        return;
    }

    unsigned scalarWidth = width <= 8 ? 8 : width <= 16 ? 16 : width <= 32 ? 32 : 64;
    builder->appendFormat("s%u", scalarWidth);
}

bool TCScalarType::usesScalar() const { return isPrimitiveByteAlignedWidth(width); }

}  // namespace P4::TC
