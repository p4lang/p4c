// Copyright 2019 Orange
// SPDX-FileCopyrightText: 2019 Orange
//
// SPDX-License-Identifier: Apache-2.0

#include "ubpfProgram.h"

#include "codeGen.h"
#include "ubpfControl.h"
#include "ubpfDeparser.h"
#include "ubpfParser.h"
#include "ubpfType.h"

namespace P4::UBPF {

bool UBPFProgram::build() {
    bool success = true;
    auto pack = toplevel->getMain();
    if (pack->type->name != "ubpf")
        ::P4::warning(ErrorType::WARN_INVALID,
                      "%1%: the main ubpf package should be called ubpf"
                      "; are you using the wrong architecture?",
                      pack->type->name);

    if (pack->getConstructorParameters()->size() != 3) {
        ::P4::error(ErrorType::ERR_MODEL, "Expected toplevel package %1% to have 3 parameters",
                    pack->type);
        return false;
    }

    auto pb = pack->getParameterValue(model.pipeline.parser.name)->to<IR::ParserBlock>();
    BUG_CHECK(pb != nullptr, "No parser block found");
    parser = new UBPFParser(this, pb, typeMap);
    success = parser->build();
    if (!success) return success;

    auto cb = pack->getParameterValue(model.pipeline.control.name)->to<IR::ControlBlock>();
    BUG_CHECK(cb != nullptr, "No control block found");
    const auto *controlParams = cb->container->type->applyParams;
    // The third control parameter holds the standard metadata.
    if (controlParams->size() == 3) {
        stdMetadataVar = controlParams->parameters.at(2)->name.name;
    }
    control = new UBPFControl(this, cb, parser->headers);
    success = control->build();

    if (!success) return success;

    auto dpb = pack->getParameterValue(model.pipeline.deparser.name)->to<IR::ControlBlock>();
    BUG_CHECK(dpb != nullptr, "No deparser block found");
    deparser = new UBPFDeparser(this, dpb, parser->headers);
    success = deparser->build();

    return success;
}

void UBPFProgram::emitC(UbpfCodeBuilder *builder, const std::filesystem::path &headerFile) {
    emitGeneratedComment(builder);

    builder->appendFormat("#include \"%s\"", headerFile);
    builder->newline();

    builder->target->emitIncludes(builder);
    emitPreamble(builder);
    builder->target->emitUbpfHelpers(builder);

    builder->emitIndent();
    control->emitTableInstances(builder);

    builder->emitIndent();
    builder->target->emitChecksumHelpers(builder);

    builder->emitIndent();
    builder->target->emitMain(builder, "entry"_cs, contextVar, stdMetadataVar);
    builder->blockStart();

    emitPktVariable(builder);

    emitPacketLengthVariable(builder);

    emitHeaderInstances(builder);
    builder->append(" = ");
    parser->headerType->emitInitializer(builder);
    builder->endOfStatement(true);

    emitMetadataInstance(builder);
    builder->append(" = ");
    parser->metadataType->emitInitializer(builder);
    builder->endOfStatement(true);

    emitLocalVariables(builder);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("goto %v;", IR::ParserState::start);
    builder->newline();

    parser->emit(builder);

    emitPipeline(builder);

    builder->emitIndent();
    builder->appendFormat("%v:\n", endLabel);
    builder->emitIndent();
    builder->blockStart();
    deparser->emit(builder);
    builder->blockEnd(true);

    builder->emitIndent();
    builder->appendFormat("if (%v)\n", control->passVariable);
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendFormat("return %v;\n", builder->target->forwardReturnCode());
    builder->decreaseIndent();
    builder->emitIndent();
    builder->appendLine("else");
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendFormat("return %v;\n", builder->target->dropReturnCode());
    builder->decreaseIndent();
    builder->blockEnd(true);
}

void UBPFProgram::emitH(EBPF::CodeBuilder *builder, const std::filesystem::path &) {
    emitGeneratedComment(builder);
    builder->appendLine("#ifndef _P4_GEN_HEADER_");
    builder->appendLine("#define _P4_GEN_HEADER_");
    builder->target->emitIncludes(builder);
    builder->newline();
    emitTypes(builder);
    builder->newline();
    emitTableDefinition(builder);
    builder->newline();
    control->emitTableTypes(builder);
    builder->appendLine("#if CONTROL_PLANE");
    builder->appendLine("static void init_tables() ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("uint32_t %s = 0;", zeroKey.c_str());
    builder->newline();
    control->emitTableInitializers(builder);
    builder->blockEnd(true);
    builder->appendLine("#endif");
    builder->appendLine("#endif");
}

void UBPFProgram::emitPreamble(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendLine("#define BPF_MASK(t, w) ((((t)(1)) << (w)) - (t)1)");
    builder->appendLine("#define BYTES(w) ((w) / 8)");
    builder->newline();
    builder->appendLine("void* memcpy(void* dest, const void* src, size_t num);");
    builder->newline();
    builder->appendLine(
        "static inline __attribute__((always_inline)) int "
        "ebpf_mem_eq(const void *a, const void *b, unsigned int n) {\n"
        "    const unsigned char *p = (const unsigned char *)a;\n"
        "    const unsigned char *q = (const unsigned char *)b;\n"
        "    unsigned char diff = 0;\n"
        "    for (unsigned int i = 0; i < n; i++) {\n"
        "        diff |= p[i] ^ q[i];\n"
        "    }\n"
        "    return diff == 0;\n"
        "}");
    builder->newline();
}

void UBPFProgram::emitTypes(EBPF::CodeBuilder *builder) {
    for (auto d : program->objects) {
        if (d->is<IR::Type>() && !d->is<IR::IContainer>() && !d->is<IR::Type_Extern>() &&
            !d->is<IR::Type_Parser>() && !d->is<IR::Type_Control>() && !d->is<IR::Type_Typedef>() &&
            !d->is<IR::Type_Error>()) {
            CHECK_NULL(UBPFTypeFactory::instance);
            auto type = UBPFTypeFactory::instance->create(d->to<IR::Type>());
            if (type == nullptr) continue;
            type->emit(builder);
            builder->newline();
        }
        if (const auto *method = d->to<IR::Method>()) {
            if (!method->srcInfo.isValid()) {
                continue;
            }
            // Ignore methods originating from core.p4 and ubpf_model.p4 because they are already
            // defined.
            // TODO: Maybe we should still generate declarations for these methods?
            if (isLibraryMethod(method->controlPlaneName())) {
                continue;
            }
            EBPF::EBPFMethodDeclaration methodInstance(method);
            methodInstance.emit(builder);
            builder->newline();
        }
    }
}

void UBPFProgram::emitTableDefinition(EBPF::CodeBuilder *builder) const {
    builder->append("enum ");
    builder->append("ubpf_map_type");
    builder->spc();
    builder->blockStart();

    builder->emitIndent();
    builder->append("UBPF_MAP_TYPE_ARRAY = 1,");
    builder->newline();

    builder->emitIndent();
    builder->append("UBPF_MAP_TYPE_HASHMAP = 4,");
    builder->newline();

    builder->emitIndent();
    builder->append("UBPF_MAP_TYPE_LPM_TRIE = 5,");
    builder->newline();

    builder->blockEnd(false);
    builder->endOfStatement(true);

    // definition of ubpf map
    builder->append("struct ");
    builder->append("ubpf_map_def");
    builder->spc();
    builder->blockStart();

    builder->emitIndent();
    builder->append("enum ubpf_map_type type;");
    builder->newline();

    builder->emitIndent();
    builder->append("unsigned int key_size;");
    builder->newline();

    builder->emitIndent();
    builder->append("unsigned int value_size;");
    builder->newline();

    builder->emitIndent();
    builder->append("unsigned int max_entries;");
    builder->newline();

    builder->emitIndent();
    builder->append("unsigned int nb_hash_functions;");
    builder->newline();

    builder->blockEnd(false);
    builder->endOfStatement(true);
}

void UBPFProgram::emitPktVariable(UbpfCodeBuilder *builder) const {
    builder->emitIndent();
    builder->appendFormat("void *%s = ", packetStartVar.c_str());
    builder->target->emitGetPacketData(builder, contextVar);
    builder->endOfStatement(true);
}

void UBPFProgram::emitPacketLengthVariable(UbpfCodeBuilder *builder) const {
    builder->emitIndent();
    builder->appendFormat("uint32_t %s = ", lengthVar.c_str());
    builder->target->emitGetFromStandardMetadata(builder, stdMetadataVar, "packet_length"_cs);
    builder->endOfStatement(true);
}

void UBPFProgram::emitHeaderInstances(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    parser->headerType->declare(builder, parser->headers->name.name, false);
}

void UBPFProgram::emitMetadataInstance(EBPF::CodeBuilder *builder) const {
    builder->emitIndent();
    parser->metadataType->declare(builder, parser->metadata->name.name, false);
}

void UBPFProgram::emitLocalVariables(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat("int %s = 0;", offsetVar.c_str());
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("uint8_t %v = 1;", control->passVariable);
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("uint8_t %v = 0;", control->hitVariable);
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("unsigned char %s;", byteVar.c_str());
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("uint32_t %s = 0;", zeroKey.c_str());
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("int %s = -1;", packetTruncatedSizeVar.c_str());
    builder->newline();
}

void UBPFProgram::emitPipeline(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->append(IR::ParserState::accept);
    builder->append(":");
    builder->newline();
    builder->emitIndent();
    builder->blockStart();
    control->emit(builder);
    builder->blockEnd(true);
}

}  // namespace P4::UBPF
