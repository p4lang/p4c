/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_TC_TCTYPEFACTORY_H_
#define BACKENDS_TC_TCTYPEFACTORY_H_

#include "backends/ebpf/ebpfType.h"

namespace P4::TC {

/// The scalar type the TC target emits for bit<>/int<> declarations. A width
/// the target represents as a machine scalar is primitive and gets a C integer
/// type; every other width is held as a byte array.
class TCScalarType : public EBPF::EBPFScalarType {
 public:
    explicit TCScalarType(const IR::Type_Bits *bits) : EBPF::EBPFScalarType(bits) {}

    void emit(EBPF::CodeBuilder *builder) override;

 protected:
    bool usesScalar() const override;
};

/// Type factory for the TC target. It reuses the generic eBPF type
/// construction in EBPFTypeFactory::create() and overrides only the scalar
/// type the target emits for bit<>/int<> declarations.
class TCTypeFactory : public EBPF::EBPFTypeFactory {
 public:
    explicit TCTypeFactory(const P4::TypeMap *typeMap) : EBPF::EBPFTypeFactory(typeMap) {}

    static void createFactory(const P4::TypeMap *typeMap) {
        EBPF::EBPFTypeFactory::instance = new TCTypeFactory(typeMap);
    }

 protected:
    EBPF::EBPFScalarType *createScalar(const IR::Type_Bits *bits) override;
};

}  // namespace P4::TC

#endif /* BACKENDS_TC_TCTYPEFACTORY_H_ */
