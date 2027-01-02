// SPDX-FileCopyrightText: 2022 Orange
// Copyright 2022-present Orange
//
// SPDX-License-Identifier: Apache-2.0

#include "ebpfPsaDigest.h"

#include "backends/ebpf/ebpfType.h"
#include "backends/ebpf/psa/ebpfPsaDeparser.h"

namespace P4::EBPF {

class EBPFDigestPSAValueVisitor : public CodeGenInspector {
 protected:
    EBPFDigestPSA *digest;
    CodeGenInspector *codegen;
    EBPFType *valueType;

 public:
    EBPFDigestPSAValueVisitor(P4::ReferenceMap *refMap, P4::TypeMap *typeMap, EBPFDigestPSA *digest,
                              CodeGenInspector *codegen, EBPFType *valueType)
        : CodeGenInspector(refMap, typeMap),
          digest(digest),
          codegen(codegen),
          valueType(valueType) {}

    /// Handle expression like: "digest.pack(msg)", where "msg" is an existing variable.
    bool preorder(const IR::PathExpression *pe) override {
        digest->emitPushElement(builder, pe, codegen);
        return false;
    }

    /// Handle expression like: "digest.pack(metadata.msg)", where "metadata.msg" is a member from
    /// an instance of struct or header.
    bool preorder(const IR::Member *member) override {
        digest->emitPushElement(builder, member, codegen);
        return false;
    }

    /// handle expression like: "digest.pack(value)", where "value" is compile time known constant
    /// value.
    bool preorder(const IR::Constant *c) override {
        cstring tmpVar = refMap->newName("digest_entry");

        builder->emitIndent();
        builder->blockStart();

        builder->emitIndent();
        valueType->declare(builder, tmpVar, false);
        builder->append(" = ");
        codegen->visit(c);
        builder->endOfStatement(true);

        digest->emitPushElement(builder, tmpVar);

        builder->blockEnd(true);
        return false;
    }

    /// Handle expression like: "digest.pack({ expr1, expr2, ... })", where "exprN" is an any valid
    /// expression at this context.
    bool preorder(const IR::StructExpression *se) override {
        cstring tmpVar = refMap->newName("digest_entry");

        builder->emitIndent();
        builder->blockStart();

        builder->emitIndent();
        valueType->declare(builder, tmpVar, false);
        builder->endOfStatement(true);

        for (const IR::NamedExpression *f : se->components) {
            auto type = typeMap->getType(f->expression);
            cstring path = absl::StrFormat("%v.%v", tmpVar, f->name);
            codegen->emitAssignStatement(type, nullptr, path, f->expression);
            builder->newline();
        }

        digest->emitPushElement(builder, tmpVar);

        builder->blockEnd(true);
        return false;
    }
};

EBPFDigestPSA::EBPFDigestPSA(const EBPFProgram *program, const IR::Declaration_Instance *di)
    : program(program), declaration(di) {
    instanceName = EBPFObject::externalName(di);

    auto typeSpec = declaration->type->to<IR::Type_Specialized>();
    auto messageArg = typeSpec->arguments->front();
    auto messageType = program->typeMap->getType(messageArg);
    valueType = EBPFTypeFactory::instance->create(messageType->to<IR::Type_Type>()->type);

    // if message digest type is an array underlay, it's name (like "u8 [16]") can't be simply
    // passed to map instance definition because there is defined as a pointer. This cause
    // compilation error, so in this case typedef must be used.
    if (valueType->is<EBPFScalarType>()) {
        unsigned width = valueType->to<EBPFScalarType>()->implementationWidthInBits();
        if (!EBPFScalarType::generatesScalar(width)) {
            valueTypeName = instanceName + "_value";
        }
    }
}

void EBPFDigestPSA::emitTypes(CodeBuilder *builder) {
    if (!valueTypeName.isNullOrEmpty()) {
        builder->append("typedef ");
        valueType->declare(builder, valueTypeName, false);
        builder->endOfStatement();
    }
}

void EBPFDigestPSA::emitInstance(CodeBuilder *builder) const {
    builder->appendFormat("REGISTER_TABLE_NO_KEY_TYPE(%v, BPF_MAP_TYPE_QUEUE, 0, ", instanceName);

    if (valueTypeName.isNullOrEmpty()) {
        valueType->declare(builder, cstring::empty, false);
    } else {
        builder->append(valueTypeName);
    }
    builder->appendFormat(", %d)", maxDigestQueueSize);
    builder->newline();
}

void EBPFDigestPSA::processMethod(CodeBuilder *builder, cstring method,
                                  const IR::MethodCallExpression *expr,
                                  DeparserBodyTranslatorPSA *visitor) {
    if (method == "pack") {
        auto arg = expr->arguments->front();
        EBPFDigestPSAValueVisitor dg(program->refMap, program->typeMap, this, visitor, valueType);
        dg.setBuilder(builder);
        arg->apply(dg);
    } else {
        ::P4::error(ErrorType::ERR_UNSUPPORTED, "%1%: unsupported method call for Digest",
                    expr->method);
    }
}

void EBPFDigestPSA::emitAddressOfIfNeeded(CodeBuilder *builder, const IR::Expression *elem,
                                          Inspector *codegen) const {
    const auto *pe = elem->to<IR::PathExpression>();
    auto *cg = dynamic_cast<CodeGenInspector *>(codegen);
    if (pe == nullptr || cg == nullptr || !cg->isPointerVariable(pe->path->name.name)) {
        builder->append("&");
    }
}

void EBPFDigestPSA::emitPushElement(CodeBuilder *builder, const IR::Expression *elem,
                                    Inspector *codegen) const {
    builder->emitIndent();
    builder->appendFormat("bpf_map_push_elem(&%v, ", instanceName);
    emitAddressOfIfNeeded(builder, elem, codegen);
    codegen->visit(elem);
    builder->append(", BPF_EXIST)");
    builder->endOfStatement(true);
}

void EBPFDigestPSA::emitPushElement(CodeBuilder *builder, cstring elem) const {
    builder->emitIndent();
    builder->appendFormat("bpf_map_push_elem(&%v, &%v, BPF_EXIST)", instanceName, elem);
    builder->endOfStatement(true);
}

}  // namespace P4::EBPF
