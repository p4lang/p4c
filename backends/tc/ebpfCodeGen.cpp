// Copyright (C) 2023 Intel Corporation
// SPDX-FileCopyrightText: 2023 Intel Corporation
//
// SPDX-License-Identifier: Apache-2.0

#include "ebpfCodeGen.h"

#include <regex>

#include "tcTarget.h"

namespace P4::TC {

DeparserBodyTranslatorPNA::DeparserBodyTranslatorPNA(const IngressDeparserPNA *deparser)
    : CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      DeparserBodyTranslatorPSA(deparser),
      PnaCodeGenInspector(deparser->program->refMap, deparser->program->typeMap) {
    setName("DeparserBodyTranslatorPNA");
}

// =====================PNAEbpfGenerator=============================
void PNAEbpfGenerator::emitPNAIncludes(EBPF::CodeBuilder *builder) const {
    builder->appendLine("#include <stdbool.h>");
    builder->appendLine("#include <linux/if_ether.h>");
    builder->appendLine("#include \"pna.h\"");
}

cstring PNAEbpfGenerator::getProgramName() const { return cstring(options.file.stem()); }

void PNAEbpfGenerator::emitPreamble(EBPF::CodeBuilder *builder) const {
    emitCommonPreamble(builder);
    builder->newline();
}

void PNAEbpfGenerator::emitCommonPreamble(EBPF::CodeBuilder *builder) const {
    builder->newline();
    builder->appendLine("#define EBPF_MASK(t, w) ((((t)(1)) << (w)) - (t)1)");
    builder->appendLine("#define BYTES(w) ((w) / 8)");
    builder->appendLine("#define BYTES_ROUND_UP(w) (((w) + (8) - 1) / (8))");
    builder->appendLine(
        "#define write_partial_ex(a, w, s, v) do { *((u8*)a) = ((*((u8*)a)) "
        "& ~(EBPF_MASK(u8, w) << s)) | ((EBPF_MASK(u8, w) & (v)) << s) ; } while (0)");
    builder->appendLine(
        "#define write_byte(base, offset, v) do { "
        "*(u8*)((base) + (offset)) = (v); "
        "} while (0)");
    builder->target->emitPreamble(builder);
}

void PNAEbpfGenerator::emitInternalStructures(EBPF::CodeBuilder *builder) const {
    builder->appendLine("struct p4tc_filter_fields p4tc_filter_fields;");
    builder->newline();
    builder->append(
        "struct internal_metadata {\n"
        "    __u16 pkt_ether_type;\n"
        "} __attribute__((aligned(4)));\n\n"
        "struct skb_aggregate {\n"
        "    struct p4tc_skb_meta_get get;\n"
        "    struct p4tc_skb_meta_set set;\n"
        "};\n");
    builder->newline();
}

/* Generate headers and structs in p4 prog */
void PNAEbpfGenerator::emitTypes(EBPF::CodeBuilder *builder) const {
    pipeline->parser->emitTypes(builder);
    pipeline->control->emitTableTypes(builder);
    pipeline->deparser->emitTypes(builder);
    builder->newline();
}

void PNAEbpfGenerator::emitGlobalHeadersMetadata(EBPF::CodeBuilder *builder) const {
    builder->append("struct hdr_md ");
    builder->blockStart();
    builder->emitIndent();

    pipeline->parser->headerType->declare(builder, "cpumap_hdr"_cs, false);
    builder->endOfStatement(true);
    builder->emitIndent();
    auto user_md_type = pipeline->typeMap->getType(pipeline->control->user_metadata);
    BUG_CHECK(user_md_type != nullptr, "cannot declare user metadata");
    auto userMetadataType = EBPF::EBPFTypeFactory::instance->create(user_md_type);
    userMetadataType->declare(builder, "cpumap_usermeta"_cs, false);
    builder->endOfStatement(true);

    builder->emitIndent();
    builder->appendFormat("unsigned %s", pipeline->offsetVar.c_str());
    builder->endOfStatement(true);

    // The parser publishes its error in the same per-CPU entry as the headers;
    // the control block reads it from there.  Keeping it out of skb->cb lets
    // the parser store it through the map pointer instead of the packet
    // context, which the kernel verifier accepts only for constant offsets.
    builder->emitIndent();
    builder->append("ParserError_t parser_error");
    builder->endOfStatement(true);

    // additional field to avoid compiler errors when both headers and user_metadata are empty.
    builder->emitIndent();
    builder->append("__u8 __hook");
    builder->endOfStatement(true);

    // Keep the 292-byte create/update block in per-CPU metadata, off the stack.
    if (!tcIR->add_on_miss_tables.empty() || tcIR->uses_set_entry_expire_time) {
        builder->emitIndent();
        builder->append("struct p4tc_table_entry_create_bpf_params__local p4tc_create_params");
        builder->endOfStatement(true);
    }

    builder->blockEnd(false);
    builder->endOfStatement(true);
    builder->newline();
}

void PNAEbpfGenerator::emitP4TCFilterFields(EBPF::CodeBuilder *builder) const {
    builder->append("struct p4tc_filter_fields ");
    builder->blockStart();

    builder->emitIndent();
    builder->appendFormat("__u32 pipeid");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__u32 handle");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__u32 classid");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__u32 chain");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__u32 blockid");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__be16 proto");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__u16 prio");
    builder->endOfStatement(true);
    emitP4TCActionParam(builder);
    builder->blockEnd(false);
    builder->endOfStatement(true);
    builder->newline();
}

void PNAEbpfGenerator::emitP4TCActionParam(EBPF::CodeBuilder *builder) const {
    for (auto table : tcIR->tcPipeline->tableDefs) {
        if (table->isTcMayOverrideMiss) {
            cstring tblName = table->getTableName();
            cstring defaultActionName = table->defaultMissAction->getActionName();
            defaultActionName = defaultActionName.substr(
                defaultActionName.find('/') - defaultActionName.begin() + 1,
                defaultActionName.size());
            for (auto param : table->defaultMissActionParams) {
                cstring paramName = param->paramDetail->getParamName();
                cstring placeholder = tblName + "_" + defaultActionName + "_" + paramName;
                cstring paramDecl = param->paramDetail->getParamDecl(placeholder);
                builder->emitIndent();
                builder->append(paramDecl);
                builder->endOfStatement(true);
            }
        }
        if (table->isTcMayOverrideHit) {
            cstring tblName = table->getTableName();
            cstring defaultActionName = table->defaultHitAction->getActionName();
            defaultActionName = defaultActionName.substr(
                defaultActionName.find('/') - defaultActionName.begin() + 1,
                defaultActionName.size());
            for (auto param : table->defaultHitActionParams) {
                cstring paramName = param->paramDetail->getParamName();
                cstring placeholder = tblName + "_" + defaultActionName + "_" + paramName;
                cstring paramDecl = param->paramDetail->getParamDecl(placeholder);
                builder->emitIndent();
                builder->append(paramDecl);
                builder->endOfStatement(true);
            }
        }
    }
}

void PNAEbpfGenerator::emitPipelineInstances(EBPF::CodeBuilder *builder) const {
    pipeline->parser->emitValueSetInstances(builder);

    builder->target->emitTableDecl(builder, "hdr_md_cpumap"_cs, EBPF::TablePerCPUArray, "u32"_cs,
                                   "struct hdr_md"_cs, 2);
}

// =====================PNAArchTC=============================
void PNAArchTC::emit(EBPF::CodeBuilder *builder) const {
    /**
     * Structure of a C Post Parser program for PNA
     * 1. Automatically generated comment
     * 2. Includes
     * 3. Headers, structs
     * 4. TC Pipeline program for post-parser.
     */

    // 1. Automatically generated comment.
    // Note we use inherited function from EBPFProgram.
    xdp->emitGeneratedComment(builder);

    /*
     * 2. Include header file.
     */
    cstring headerFile = getProgramName() + "_parser.h";
    builder->appendFormat("#include \"%v\"", headerFile);
    builder->newline();
    /*
     * 3. Headers, structs
     */
    emitInternalStructures(builder);
    emitTypes(builder);

    /*
     * 4. TC Pipeline program for post-parser.
     */
    pipeline->emit(builder);

    builder->target->emitLicense(builder, pipeline->license);
}

void PNAArchTC::emitInstances(EBPF::CodeBuilder *builder) const {
    builder->appendLine("REGISTER_START()");

    if (options.xdp2tcMode == XDP2TC_CPUMAP) {
        builder->target->emitTableDecl(builder, "xdp2tc_cpumap"_cs, EBPF::TablePerCPUArray,
                                       "u32"_cs, "u16"_cs, 1);
    }

    emitPipelineInstances(builder);
    builder->appendLine("REGISTER_END()");
    builder->newline();
}

void PNAArchTC::emitGlobalFunctions(EBPF::CodeBuilder *builder) const {
    const char *code =
        "static inline u32 getPrimitive32(u8 *a, int size) {\n"
        "   if(size <= 16 || size > 24) {\n"
        "       bpf_printk(\"Invalid size.\");\n"
        "   }\n"
        "   return  ((((u32)a[2]) <<16) | (((u32)a[1]) << 8) | a[0]);\n"
        "}\n"
        "static inline u64 getPrimitive64(u8 *a, int size) {\n"
        "   if(size <= 32 || size > 56) {\n"
        "       bpf_printk(\"Invalid size.\");\n"
        "   }\n"
        "   if(size <= 40) {\n"
        "       return  ((((u64)a[4]) << 32) | (((u64)a[3]) << 24) | (((u64)a[2]) << 16) | "
        "(((u64)a[1]) << 8) | a[0]);\n"
        "   } else {\n"
        "       if(size <= 48) {\n"
        "           return  ((((u64)a[5]) << 40) | (((u64)a[4]) << 32) | (((u64)a[3]) << 24) | "
        "(((u64)a[2]) << 16) | (((u64)a[1]) << 8) | a[0]);\n"
        "       } else {\n"
        "           return  ((((u64)a[6]) << 48) | (((u64)a[5]) << 40) | (((u64)a[4]) << 32) | "
        "(((u64)a[3]) << 24) | (((u64)a[2]) << 16) | (((u64)a[1]) << 8) | a[0]);\n"
        "       }\n"
        "   }\n"
        "}\n"
        "static inline void storePrimitive32(u8 *a, int size, u32 value) {\n"
        "   if(size <= 16 || size > 24) {\n"
        "       bpf_printk(\"Invalid size.\");\n"
        "   }\n"
        "   a[0] = (u8)(value);\n"
        "   a[1] = (u8)(value >> 8);\n"
        "   a[2] = (u8)(value >> 16);\n"
        "}\n"
        "static inline void storePrimitive64(u8 *a, int size, u64 value) {\n"
        "   if(size <= 32 || size > 56) {\n"
        "       bpf_printk(\"Invalid size.\");\n"
        "   }\n"
        "   a[0] = (u8)(value);\n"
        "   a[1] = (u8)(value >> 8);\n"
        "   a[2] = (u8)(value >> 16);\n"
        "   a[3] = (u8)(value >> 24);\n"
        "   a[4] = (u8)(value >> 32);\n"
        "   if (size > 40) {\n"
        "       a[5] = (u8)(value >> 40);\n"
        "   }\n"
        "   if (size > 48) {\n"
        "       a[6] = (u8)(value >> 48);\n"
        "   }\n"
        "}\n";
    builder->appendLine(code);
}

void PNAArchTC::emitParser(EBPF::CodeBuilder *builder) const {
    /**
     * Structure of a C Parser program for PNA
     * 1. Automatically generated comment
     * 2. Includes
     * 3. BPF map definitions.
     * 4. TC Pipeline program for parser.
     */
    xdp->emitGeneratedComment(builder);
    cstring headerFile = getProgramName() + "_parser.h";
    builder->appendFormat("#include \"%v\"", headerFile);
    builder->newline();
    builder->newline();
    builder->appendLine("struct p4tc_filter_fields p4tc_filter_fields;");
    builder->newline();
    pipeline->name = "tc-parse"_cs;
    pipeline->sectionName = "p4tc/parse"_cs;
    pipeline->functionName = pipeline->name.replace('-', '_') + "_func";
    pipeline->emit(builder);
    builder->target->emitLicense(builder, pipeline->license);
}

void PNAArchTC::emitHeader(EBPF::CodeBuilder *builder) const {
    (void)builder;
    BUG("should never be here");
}

void PNAArchTC::emitHeaderIncludes(EBPF::CodeBuilder *builder) const {
    xdp->emitGeneratedComment(builder);
    builder->target->emitIncludes(builder);
    emitPNAIncludes(builder);
}

void PNAArchTC::emitHeaderDefs(EBPF::CodeBuilder *builder) const {
    emitPreamble(builder);
    for (auto type : ebpfTypes) {
        type->emit(builder);
    }
    PNAErrorCodesGen errorGen(builder);
    pipeline->program->apply(errorGen);
    emitGlobalHeadersMetadata(builder);
    emitP4TCFilterFields(builder);
    //  BPF map definitions.
    emitInstances(builder);
    emitGlobalFunctions(builder);
}

// =====================TCIngressPipelinePNA=============================
void TCIngressPipelinePNA::emitCPUMAPInitializers(EBPF::CodeBuilder *builder) {
    emitCPUMAPLookup(builder);
    builder->emitIndent();
    builder->appendLine("if (!hdrMd)");
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendFormat("return %v;", dropReturnCode());
    builder->newline();
    builder->decreaseIndent();

    // Large constant memsets exceed the BPF backend's inline expansion limit.
    // Keep small instances inline and clear larger map values with bounded stores.
    builder->emitIndent();
    builder->append("if (sizeof(struct hdr_md) <= 256) ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine("__builtin_memset(hdrMd, 0, sizeof(struct hdr_md));");
    builder->blockEnd(false);
    builder->append(" else ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine("#pragma clang loop unroll(disable)");
    builder->emitIndent();
    builder->append("for (u32 hdr_md_i = 0; hdr_md_i < sizeof(struct hdr_md); hdr_md_i++) ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine("((volatile u8 *)hdrMd)[hdr_md_i] = 0;");
    builder->blockEnd(true);
    builder->blockEnd(true);
}

// A cached metadata field keeps the field's own C type so that the cached
// region preserves the field's assignment semantics (truncation and wrapping
// on assignment). Only types the tc target represents as an integer scalar
// can be cached; the width test is the target's shared scalar-width predicate.
static bool cacheableLocalType(const P4::TypeMap *typeMap, const IR::Type *type) {
    auto *canonical = typeMap->getTypeType(type, true);
    if (canonical == nullptr) return false;
    if (canonical->is<IR::Type_Boolean>()) return true;
    auto *bits = canonical->to<IR::Type_Bits>();
    if (bits == nullptr) return false;
    return isPrimitiveByteAlignedWidth(bits->size);
}

namespace {

/// Records which of the given parser-local variables the visited IR refers to.
class ParserLocalUses : public Inspector {
    const std::set<cstring> &locals;
    std::set<cstring> &used;

 public:
    ParserLocalUses(const std::set<cstring> &locals, std::set<cstring> &used)
        : locals(locals), used(used) {}
    bool preorder(const IR::PathExpression *path) override {
        if (locals.count(path->path->name.name)) used.insert(path->path->name.name);
        return false;
    }
};

/// Records whether the visited expression bounds a metadata member from above:
/// a relation comparing the member with a constant such that the member must
/// stay below that constant. A verify that merely mentions the member, for
/// example one that tests its low bits, does not bound it, and a lower bound is
/// a different constraint from the one the outline check enforces.
class MetadataBoundUses : public Inspector {
    const P4::ReferenceMap *refMap;
    const IR::Parameter *metadata;
    cstring field;

    bool isField(const IR::Expression *expression) const {
        auto *member = expression->to<IR::Member>();
        if (member == nullptr || member->member.name != field) return false;
        auto *path = member->expr->to<IR::PathExpression>();
        return path != nullptr && refMap->getDeclaration(path->path, true) == metadata;
    }

 public:
    bool used = false;

    MetadataBoundUses(const P4::ReferenceMap *refMap, const IR::Parameter *metadata, cstring field)
        : refMap(refMap), metadata(metadata), field(field) {}

    bool preorder(const IR::Operation_Relation *relation) override {
        bool upper = false;
        if (isField(relation->left) && relation->right->is<IR::Constant>())
            upper = relation->is<IR::Leq>() || relation->is<IR::Lss>();
        else if (isField(relation->right) && relation->left->is<IR::Constant>())
            upper = relation->is<IR::Geq>() || relation->is<IR::Grt>();
        if (upper) {
            used = true;
            return false;
        }
        return true;
    }
};

}  // namespace

// Outlined states get a private copy of each parser local, so a local shared
// with code outside the region would not carry its value across the helper.
// An extern instance has the same problem in a sharper form: the helper
// registers its own copy, whose state starts fresh on every call, so an
// instance whose state is written in one place and read in another would
// silently lose the update. An instance used only inside one region is
// supported, because the helper's copy then lives exactly as long as the whole
// parse of that region.
static bool checkOutlineLocals(EBPFPnaParser *parser) {
    std::set<cstring> locals;
    std::set<cstring> instanceNames;
    std::map<cstring, const IR::Declaration_Instance *> instances;
    for (auto *local : parser->parserBlock->container->parserLocals) {
        if (local->is<IR::Declaration_Variable>()) {
            locals.insert(local->getName().name);
        } else if (local->is<IR::Declaration_Instance>()) {
            instanceNames.insert(local->getName().name);
            instances.emplace(local->getName().name, local->to<IR::Declaration_Instance>());
        }
    }
    // Which regions use each instance, and whether any state outside every
    // region uses it. A state is classified once, so a use in one region is
    // never counted as a use outside another region.
    std::map<cstring, std::set<size_t>> stateRegions;
    for (size_t index = 0; index < parser->outlineRegions.size(); ++index)
        for (auto &name : parser->outlineRegions[index].states) stateRegions[name].insert(index);

    std::map<cstring, std::set<size_t>> instanceRegions;
    std::set<cstring> instanceOutside;
    for (auto *state : parser->states) {
        std::set<cstring> instancesUsed;
        ParserLocalUses instanceUses(instanceNames, instancesUsed);
        state->state->apply(instanceUses);
        if (instancesUsed.empty()) continue;
        auto found = stateRegions.find(state->state->name.name);
        if (found == stateRegions.end()) {
            instanceOutside.insert(instancesUsed.begin(), instancesUsed.end());
            continue;
        }
        for (auto index : found->second)
            for (auto &name : instancesUsed) instanceRegions[name].insert(index);
    }
    // A parser local variable crosses the region when it is read or written on
    // both sides of the helper boundary: the helper's copy would not carry the
    // value back out.
    for (size_t index = 0; index < parser->outlineRegions.size(); ++index) {
        const auto &region = parser->outlineRegions[index];
        std::set<cstring> inside, outside;
        for (auto *state : parser->states) {
            bool isInside = region.states.count(state->state->name.name) != 0;
            ParserLocalUses uses(locals, isInside ? inside : outside);
            state->state->apply(uses);
        }
        for (auto name : inside) {
            if (!outside.count(name)) continue;
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "Parser local '%1%' crosses the boundary of the outlined region starting "
                        "at state '%2%'",
                        name, region.startState);
            return false;
        }
    }
    for (auto &entry : instanceRegions) {
        if (entry.second.size() == 1 && !instanceOutside.count(entry.first)) continue;
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "Parser local '%1%' is an extern instance whose state would not cross the "
                    "boundary of the outlined region starting at state '%2%'; an outlined region "
                    "can use an extern instance only if every use of it is inside that region",
                    entry.first, parser->outlineRegions[*entry.second.begin()].startState);
        return false;
    }
    for (size_t index = 0; index < parser->outlineRegions.size(); ++index) {
        for (auto &entry : instanceRegions) {
            if (entry.second.count(index) != 0)
                parser->outlineRegions[index].instances.push_back(entry.first);
        }
    }
    return true;
}

// A region's metadata bound can be stated in the program: a verify() on the
// field as the entry state's first statement narrows the scalar the region
// caches the field in, and that narrowing is what the helper's bounds proof
// needs. A verify after a packet access is not an entry precondition, so only
// the statements before the first packet access are considered.
static const IR::MethodCallExpression *entryVerifyOf(EBPFPnaParser *parser, cstring stateName,
                                                     cstring field) {
    auto *refMap = parser->program->refMap;
    for (auto *state : parser->states) {
        if (state->state->name.name != stateName) continue;
        for (auto *component : state->state->components) {
            auto *statement = component->to<IR::MethodCallStatement>();
            if (statement == nullptr) continue;
            auto *call = statement->methodCall;
            if (auto *method = call->method->to<IR::Member>()) {
                auto *path = method->expr->to<IR::PathExpression>();
                if (path != nullptr && refMap->getDeclaration(path->path, true) == parser->packet)
                    return nullptr;
            }
            auto *name = call->method->to<IR::PathExpression>();
            if (name == nullptr || name->path->name.name != IR::ParserState::verify) continue;
            MetadataBoundUses uses(refMap, parser->user_metadata, field);
            call->apply(uses);
            if (uses.used) return call;
        }
        return nullptr;
    }
    return nullptr;
}

void TCIngressPipelinePNA::emitParserOutline(EBPF::CodeBuilder *builder) {
    BUG_CHECK(parser != nullptr, "Parser is missing");
    auto *parser = this->parser->checkedTo<EBPFPnaParser>();
    if (!parser->hasOutline()) return;

    auto headerType = parser->headerType->to<EBPF::EBPFStructType>();
    BUG_CHECK(headerType != nullptr, "Parser header type is not a struct");
    auto metaType = EBPF::EBPFTypeFactory::instance->create(
        parser->program->typeMap->getType(parser->user_metadata));
    auto metaStruct = metaType->to<EBPF::EBPFStructType>();
    BUG_CHECK(metaStruct != nullptr, "Parser metadata type is not a struct");

    auto metadataField = [&](cstring name) -> EBPF::EBPFType * {
        for (auto *field : metaStruct->fields)
            if (field->field->name.name == name) return field->type;
        return nullptr;
    };
    auto scalarMetadataField = [&](cstring name, const char *option) {
        const IR::Type *fieldType = nullptr;
        for (auto *field : metaStruct->fields) {
            if (field->field->name.name == name) {
                fieldType = field->field->type;
                break;
            }
        }
        if (fieldType == nullptr) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "Outline parser %1% field '%2%' is not a member of the user metadata",
                        option, name);
            return false;
        }
        if (!cacheableLocalType(parser->program->typeMap, fieldType)) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "Outline parser %1% supports only boolean and scalar integer metadata "
                        "fields; '%2%' is not one",
                        option, name);
            return false;
        }
        return true;
    };
    for (const auto &region : parser->outlineRegions) {
        if (region.localField && !scalarMetadataField(region.localField, "local")) return;
        if (region.boundField && !scalarMetadataField(region.boundField, "bound")) return;
    }
    // The entry check rejects before the program's own verify can run, so the
    // two cannot both state the bound: the option would replace the program's
    // error with its own and its source location with none.
    for (const auto &region : parser->outlineRegions) {
        if (!region.boundField) continue;
        if (auto *verify = entryVerifyOf(parser, region.startState, region.boundField)) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "%1% bounds '%2%' at the outlined region's entry, so "
                        "--tc-outline-parser-bound=%2% would reject first with its own error",
                        verify, region.boundField);
            return;
        }
    }
    if (!checkOutlineLocals(parser)) return;

    // The cache name is a stem only: prefixing it keeps it clear of the
    // helper's own locals and parameters, and newName() keeps it clear of every
    // other name the program uses. The helper's labels must also stay clear of
    // the parser state names, which are emitted as labels in the same function.
    std::set<cstring> stateNames;
    for (auto *state : parser->states) stateNames.insert(state->state->name.name);
    auto outlineLabel = [&](std::string_view base) {
        cstring name = refMap->newName(base);
        while (stateNames.count(name)) name = refMap->newName(base);
        return name;
    };
    for (auto &region : parser->outlineRegions) {
        if (region.localField) region.localName = refMap->newName("p4tc_cache_" + region.localName);
        region.doneLabel = outlineLabel("p4tc_outline_done");
        region.noMatchLabel = outlineLabel("p4tc_outline_no_match");
    }

    std::map<cstring, const IR::Declaration *> instanceDecls;
    for (auto *local : parser->parserBlock->container->parserLocals) {
        if (local->is<IR::Declaration_Instance>())
            instanceDecls.emplace(local->getName().name, local);
    }
    for (const auto &region : parser->outlineRegions)
        for (auto &name : region.instances) parser->outlinedInstances.insert(name);

    cstring metaName = parser->user_metadata->name.name;
    for (const auto &region : parser->outlineRegions) {
        EBPF::CodeBuilder helper(builder->target);
        // The helper owns its own copy of the cached metadata field. The copy
        // lives for exactly one call, so every exit writes it back.
        auto writeBack = [&]() {
            if (!region.localField) return;
            helper.appendFormat("%s->%s = %s; ", metaName.c_str(), region.localField.c_str(),
                                region.localName.c_str());
        };

        helper.append("__attribute__((noinline)) unsigned int ");
        helper.append(region.helperName.c_str());
        helper.append("(");
        helper.appendFormat("%s *%s, ", builder->target->packetDescriptorType().c_str(),
                            model.CPacketName.str());
        if (!region.noHdr)
            helper.appendFormat("struct %s *%s, ", headerType->name.c_str(),
                                parser->headers->name.name.c_str());
        helper.appendFormat("struct %s *%s, ", metaStruct->name.c_str(), metaName.c_str());
        helper.append("unsigned int ebpf_outline_offset)");
        helper.newline();
        helper.blockStart();

        emittingOutlineHelper = true;
        emitLocalVariables(&helper);
        emittingOutlineHelper = false;

        helper.emitIndent();
        if (region.noHdr)
            helper.appendFormat("if (!%s) {", metaName.c_str());
        else
            helper.appendFormat("if (!%s || !%s) {", parser->headers->name.name.c_str(),
                                metaName.c_str());
        helper.newline();
        helper.emitIndent();
        helper.emitIndent();
        helper.append("return 0x80000000u | ((unsigned)PacketTooShort << 16);");
        helper.newline();
        helper.emitIndent();
        helper.append("}");
        helper.newline();
        if (region.localField) {
            helper.emitIndent();
            auto *fieldType = metadataField(region.localField);
            BUG_CHECK(fieldType != nullptr, "outline local field was validated");
            fieldType->declare(&helper, region.localName, false);
            helper.appendFormat(" = %s->%s;", metaName.c_str(), region.localField.c_str());
            helper.newline();
        }
        if (region.offsetMaxSet) {
            helper.emitIndent();
            helper.appendFormat("if ((ebpf_outline_offset & 7) || ebpf_outline_offset > %u * 8) {",
                                region.offsetMax);
            helper.newline();
            helper.emitIndent();
            helper.emitIndent();
            writeBack();
            helper.append("return 0x80000000u | ((unsigned)PacketTooShort << 16);");
            helper.newline();
            helper.emitIndent();
            helper.append("}");
            helper.newline();
        }
        if (region.boundField) {
            helper.emitIndent();
            if (region.boundField == region.localField) {
                helper.appendFormat("if (%s > %u)", region.localName.c_str(), region.boundValue);
            } else {
                helper.appendFormat("if (%s->%s > %u)", metaName.c_str(), region.boundField.c_str(),
                                    region.boundValue);
            }
            helper.blockStart();
            helper.emitIndent();
            writeBack();
            helper.append("return 0x80000000u | ((unsigned)PacketTooShort << 16);");
            helper.newline();
            helper.blockEnd(true);
            helper.newline();
        }
        helper.emitIndent();
        helper.appendFormat("unsigned %s = 0;", offsetVar.c_str());
        helper.newline();
        helper.emitIndent();
        helper.appendFormat("u32 ebpf_outline_base = ebpf_outline_offset >> 3;");
        helper.newline();
        helper.emitIndent();
        helper.appendFormat("%s = (u8 *)%s + ebpf_outline_base;", packetStartVar.c_str(),
                            packetStartVar.c_str());
        helper.newline();
        helper.emitIndent();
        helper.appendFormat("%s = %s;", headerStartVar.c_str(), packetStartVar.c_str());
        helper.newline();

        for (auto l : parser->parserBlock->container->parserLocals) {
            if (l->is<IR::Declaration_Variable>()) parser->emitDeclaration(&helper, l);
        }

        // Register this region's extern instances against the helper while its
        // states are emitted: the visitor resolves a checksum call through the
        // parser's instance map, and the variables the instance emits belong in
        // this function. The map entry is dropped afterwards so the normal
        // parser body registers its own copy instead of emitting calls against
        // a name this helper declares.
        for (auto &name : region.instances) {
            auto found = instanceDecls.find(name);
            if (found == instanceDecls.end()) continue;
            parser->emittingHelperInstance = true;
            parser->emitDeclaration(&helper, found->second);
            parser->emittingHelperInstance = false;
        }

        helper.emitIndent();
        helper.appendFormat("goto %s;", region.startState.c_str());
        helper.newline();

        parser->visitor->setBuilder(&helper);
        auto *visitor = static_cast<PnaStateTranslationVisitor *>(parser->visitor);
        visitor->outlineRegion = &region;
        for (auto s : parser->states) {
            if (!region.states.count(s->state->name.name)) continue;
            parser->visitor->setState(s);
            s->state->apply(*parser->visitor);
        }
        visitor->outlineRegion = nullptr;
        parser->visitor->setBuilder(builder);
        for (auto &name : region.instances) parser->checksums.erase(name);

        helper.emitIndent();
        helper.append(region.doneLabel.c_str());
        helper.append(":");
        helper.newline();
        // The result carries the consumed bits in sixteen bits; anything larger
        // would corrupt the error field, so such a region rejects instead.
        helper.emitIndent();
        helper.appendFormat("if (%s > 0xffff) {", offsetVar.c_str());
        helper.newline();
        helper.emitIndent();
        helper.emitIndent();
        writeBack();
        helper.append("return 0x80000000u | ((unsigned)ParserInvalidArgument << 16);");
        helper.newline();
        helper.emitIndent();
        helper.append("}");
        helper.newline();
        helper.emitIndent();
        writeBack();
        helper.appendFormat("return %s;", offsetVar.c_str());
        helper.newline();
        helper.emitIndent();
        helper.append("reject:");
        helper.newline();
        helper.emitIndent();
        writeBack();
        helper.appendFormat("return 0x80000000u | ((unsigned int)%s << 16) | (%s & 0xffff);",
                            errorVar.c_str(), offsetVar.c_str());
        helper.newline();
        helper.emitIndent();
        helper.append(region.noMatchLabel.c_str());
        helper.append(":");
        helper.newline();
        helper.emitIndent();
        helper.appendFormat("%s = NoMatch;", errorVar.c_str());
        helper.newline();
        helper.emitIndent();
        writeBack();
        helper.appendFormat("return 0x80000000u | ((unsigned int)%s << 16) | (%s & 0xffff);",
                            errorVar.c_str(), offsetVar.c_str());
        helper.newline();
        helper.blockEnd(true);
        helper.newline();

        builder->append(helper.toString());
    }
}

void TCIngressPipelinePNA::emit(EBPF::CodeBuilder *builder) {
    cstring msgStr, varStr;

    if (name == "tc-ingress" && tcOptions.outlineDeparser) {
        auto *d = dynamic_cast<IngressDeparserPNA *>(deparser);
        if (d != nullptr) d->outlineDeparserHeaders(builder);
    }

    if (name == "tc-parse") {
        bool oneRange = !tcOptions.outlineParserStart.empty();
        bool twoRanges = !tcOptions.outlineParserStart2.empty();
        if (twoRanges && !oneRange) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "the second --tc-outline-parser-range requires a first one");
            return;
        }
        if (tcOptions.outlineOffsetMaxSet && !oneRange) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "--tc-outline-parser-offset-max requires --tc-outline-parser-range");
            return;
        }
        if (!twoRanges && (!tcOptions.outlineParserBoundField.empty() ||
                           !tcOptions.outlineLocalField.empty() || tcOptions.outlineNoHdr2)) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "--tc-outline-parser-bound, --tc-outline-parser-local and "
                        "--tc-outline-parser-no-hdr2 apply to the second region and require a "
                        "second --tc-outline-parser-range");
            return;
        }
    }

    if (name == "tc-parse" && !tcOptions.outlineParserStart.empty()) {
        auto *parser = this->parser->checkedTo<EBPFPnaParser>();
        cstring firstHelper = refMap->newName("p4tc_parser_outline");
        if (!parser->setOutlineRange(firstHelper, cstring(tcOptions.outlineParserStart.c_str()),
                                     cstring(tcOptions.outlineParserEnd.c_str()))) {
            return;
        }
        if (!tcOptions.outlineParserStart2.empty()) {
            cstring secondHelper = refMap->newName("p4tc_parser_outline_2");
            if (!parser->setOutlineRange(secondHelper,
                                         cstring(tcOptions.outlineParserStart2.c_str()),
                                         cstring(tcOptions.outlineParserEnd2.c_str()))) {
                return;
            }
            if (!tcOptions.outlineParserBoundField.empty())
                parser->setOutlineBound(cstring(tcOptions.outlineParserBoundField.c_str()),
                                        tcOptions.outlineParserBoundValue);
            if (!tcOptions.outlineLocalField.empty())
                parser->setOutlineLocal(cstring(tcOptions.outlineLocalField.c_str()),
                                        cstring(tcOptions.outlineLocalName.c_str()),
                                        tcOptions.outlineLocalMax);
            if (tcOptions.outlineNoHdr2) parser->setOutlineNoHdr();
        }
        if (tcOptions.outlineOffsetMaxSet) parser->setOutlineOffsetMax(tcOptions.outlineOffsetMax);
        emitParserOutline(builder);
    }

    // firstly emit process() in-lined function and then the actual BPF section.
    builder->append("static __always_inline");
    builder->spc();
    // FIXME: use Target to generate metadata type
    cstring func_name = (name == "tc-parse") ? "run_parser"_cs : "process"_cs;
    builder->appendFormat(
        "int %v(%v *%s, %v %v *%v, "
        "struct pna_global_metadata *%v",
        func_name, builder->target->packetDescriptorType(), model.CPacketName.str(),
        parser->headerType->as<EBPF::EBPFStructType>().kind,
        parser->headerType->as<EBPF::EBPFStructType>().name, parser->headers->name,
        compilerGlobalMetadata);
    if (func_name == "process") builder->append(", struct skb_aggregate *sa");
    builder->append(")");
    builder->newline();

    builder->blockStart();

    emitCPUMAPHeadersInitializers(builder);
    emitLocalVariables(builder);

    builder->newline();
    emitUserMetadataInstance(builder);

    if (name == "tc-parse") {
        builder->newline();
        emitCPUMAPInitializers(builder);
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("unsigned %s = 0;", offsetVar.c_str());
    } else {
        emitCPUMAPLookup(builder);
        builder->emitIndent();
        builder->append("if (!hdrMd)");
        builder->newline();
        builder->emitIndent();
        builder->emitIndent();
        builder->appendFormat("return %v;", dropReturnCode());
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("unsigned %s = hdrMd->%s;", offsetVar.c_str(), offsetVar.c_str());
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("%s = %s + BYTES(%s);", headerStartVar.c_str(),
                              packetStartVar.c_str(), offsetVar.c_str());
    }
    builder->newline();
    emitHeadersFromCPUMAP(builder);
    builder->newline();
    emitMetadataFromCPUMAP(builder);
    builder->newline();

    if (name == "tc-parse") {
        msgStr = absl::StrFormat(
            "%v parser: parsing new packet, input_port=%%d, path=%%d, "
            "pkt_len=%%d",
            sectionName);
        varStr = absl::StrFormat("%v->packet_path", compilerGlobalMetadata);
        builder->target->emitTraceMessage(builder, msgStr.c_str(), 3, inputPortVar.c_str(), varStr,
                                          lengthVar.c_str());

        // PARSER
        parser->emit(builder);
        builder->newline();

        builder->emitIndent();
        builder->append(IR::ParserState::accept);
        builder->append(":");
        builder->newline();
    }

    if (name == "tc-ingress") {
        // CONTROL
        builder->blockStart();
        msgStr = absl::StrFormat("%v control: packet processing started", sectionName);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
        ((EBPFControlPNA *)control)->emitExternDefinition(builder);
        control->emit(builder);
        builder->blockEnd(true);
        msgStr = absl::StrFormat("%v control: packet processing finished", sectionName);
        builder->target->emitTraceMessage(builder, msgStr.c_str());

        // DEPARSER
        builder->emitIndent();
        builder->blockStart();
        msgStr = absl::StrFormat("%v deparser: packet deparsing started", sectionName);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
        deparser->emit(builder);
        msgStr = absl::StrFormat("%v deparser: packet deparsing finished", sectionName);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
        builder->blockEnd(true);
    }

    if (name == "tc-parse") {
        builder->emitIndent();
        builder->appendFormat("hdrMd->%s = %s;", offsetVar.c_str(), offsetVar.c_str());
        builder->newline();
    }
    builder->emitIndent();
    builder->appendFormat("return %d;", actUnspecCode);
    builder->newline();
    builder->blockEnd(true);

    if (name == "tc-ingress") {
        builder->target->emitCodeSection(builder, sectionName);
        builder->emitIndent();
        builder->appendFormat("int %v(%v *%s)", functionName,
                              builder->target->packetDescriptorType(), model.CPacketName.str());
        builder->spc();

        builder->blockStart();

        builder->emitIndent();

        if ((dynamic_cast<EBPFControlPNA *>(control))->touched_skb_metadata ||
            (dynamic_cast<IngressDeparserPNA *>(deparser))->touched_skb_metadata) {
            builder->append("struct skb_aggregate skbstuff = {\n");
            builder->newline();
            builder->increaseIndent();
            builder->emitIndent();
            builder->appendFormat(
                ".get = { .bitmask = P4TC_SKB_META_GET_AT_INGRESS_BIT | "
                "P4TC_SKB_META_GET_FROM_INGRESS_BIT },");
            builder->newline();
            builder->emitIndent();
            builder->appendFormat(".set = { },");
            builder->newline();
            builder->decreaseIndent();
            builder->append("};\n");
        } else {
            builder->append("struct skb_aggregate skbstuff;\n");
        }

        emitGlobalMetadataInitializer(builder);

        emitHeaderInstances(builder);
        builder->newline();

        builder->emitIndent();
        builder->appendFormat("int ret = %d;", actUnspecCode);
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("ret = %v(skb, ", func_name);

        builder->appendFormat("(%v %v *) %v, %v, &skbstuff);",
                              parser->headerType->as<EBPF::EBPFStructType>().kind,
                              parser->headerType->as<EBPF::EBPFStructType>().name,
                              parser->headers->name, compilerGlobalMetadata);

        builder->newline();
        builder->emitIndent();
        builder->appendFormat(
            "if (ret != %d) {\n"
            "        return ret;\n"
            "    }",
            actUnspecCode);
        builder->newline();

        this->emitTrafficManager(builder);

        builder->blockEnd(true);
    } else {
        builder->newline();
        builder->target->emitCodeSection(builder, sectionName);
        builder->emitIndent();
        builder->appendFormat("int %v(%v *%s)", functionName,
                              builder->target->packetDescriptorType(), model.CPacketName.str());
        builder->spc();

        builder->blockStart();

        builder->emitIndent();
        builder->appendFormat(
            "struct pna_global_metadata *%v = (struct pna_global_metadata *) skb->cb;",
            compilerGlobalMetadata);
        builder->newline();

        emitHeaderInstances(builder);
        builder->newline();

        builder->emitIndent();
        builder->appendFormat("int ret = %d;", actUnspecCode);
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("ret = %v(skb, ", func_name);

        builder->appendFormat("(%v %v *) %v, %v);",
                              parser->headerType->as<EBPF::EBPFStructType>().kind,
                              parser->headerType->as<EBPF::EBPFStructType>().name,
                              parser->headers->name, compilerGlobalMetadata);

        builder->newline();
        builder->emitIndent();
        builder->appendFormat(
            "if (ret != %d) {\n"
            "        return ret;\n"
            "    }",
            actUnspecCode);
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("return TC_ACT_PIPE;");
        builder->newline();
        builder->emitIndent();
        builder->blockEnd(true);
    }
}

void TCIngressPipelinePNA::emitGlobalMetadataInitializer(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat(
        "struct pna_global_metadata *%v = (struct pna_global_metadata *) skb->cb;",
        compilerGlobalMetadata);
    builder->newline();

    // Make sure drop and recirculate start out false
    builder->emitIndent();
    builder->append("compiler_meta__->drop = false;");
    builder->newline();
    builder->emitIndent();
    builder->append("compiler_meta__->recirculate = false;");
    builder->newline();
    builder->emitIndent();
    builder->append("compiler_meta__->egress_port = 0;");
    builder->newline();

    // workaround to make TC protocol-independent, DO NOT REMOVE
    builder->emitIndent();
    // replace ether_type only if a packet comes from XDP
    builder->appendFormat("if (!%v->recirculated) ", compilerGlobalMetadata);
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("compiler_meta__->mark = %u", packetMark);
    builder->endOfStatement(true);
    builder->emitIndent();
    // XDP2TC mode is assumed as META
    builder->append(
        "struct internal_metadata *md = "
        "(struct internal_metadata *)(unsigned long)skb->data_meta;\n"
        "        if ((void *) ((struct internal_metadata *) md + 1) <= "
        "(void *)(long)skb->data) {\n"
        "            __u16 *ether_type = (__u16 *) ((void *) (long)skb->data + 12);\n"
        "            if ((void *) ((__u16 *) ether_type + 1) > (void *) (long) skb->data_end) {\n"
        "                return TC_ACT_SHOT;\n"
        "            }\n"
        "            *ether_type = md->pkt_ether_type;\n"
        "        }\n");
    builder->blockEnd(true);
}

void TCIngressPipelinePNA::emitTrafficManager(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat("if (!%v->drop && %v->recirculate) ", compilerGlobalMetadata,
                          compilerGlobalMetadata);
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("%v->recirculated = true;", compilerGlobalMetadata);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("return TC_ACT_UNSPEC;");
    builder->newline();
    builder->blockEnd(true);
    builder->emitIndent();
    builder->appendFormat("if (!%v->drop && %v->egress_port == 0)", compilerGlobalMetadata,
                          compilerGlobalMetadata);
    builder->newline();
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendLine("return TC_ACT_OK;");
    builder->decreaseIndent();

    cstring eg_port = absl::StrFormat("%v->egress_port", compilerGlobalMetadata);
    cstring cos =
        absl::StrFormat("%v.class_of_service", control->outputStandardMetadata->name.name);
    builder->target->emitTraceMessage(
        builder, "IngressTM: Sending packet out of port %d with priority %d", 2, eg_port, cos);
    builder->emitIndent();
    builder->appendFormat("return bpf_redirect(%v->egress_port, 0)", compilerGlobalMetadata);
    builder->endOfStatement(true);
}

void TCIngressPipelinePNA::emitLocalVariables(EBPF::CodeBuilder *builder) {
    builder->newline();
    // An outlining helper runs a fragment of the parser body: it needs the
    // packet cursor, the offset and error it maintains there, and the packet
    // length when one of its states reads it. Everything else is reached only
    // by code outside a region.
    if (!emittingOutlineHelper) {
        builder->emitIndent();
        builder->appendFormat("unsigned %s_save = 0;", offsetVar.c_str());
        builder->newline();
    }
    builder->emitIndent();
    builder->appendFormat("%s %s = %s;", errorEnum.c_str(), errorVar.c_str(),
                          P4::P4CoreLibrary::instance().noError.str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("void* %s = %s;", packetStartVar.c_str(),
                          builder->target->dataOffset(model.CPacketName.toString()).c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("u8* %s = %s;", headerStartVar.c_str(), packetStartVar.c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("void* %s = %s;", packetEndVar.c_str(),
                          builder->target->dataEnd(model.CPacketName.toString()).c_str());
    builder->newline();
    if (!emittingOutlineHelper) {
        builder->emitIndent();
        builder->appendFormat("u32 %s = 0;", zeroKey.c_str());
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("u32 %s = 1;", oneKey.c_str());
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("unsigned char %s;", byteVar.c_str());
        builder->newline();
        builder->emitIndent();
        builder->appendFormat("unsigned int adv;");
        builder->newline();
    }

    if (!emittingOutlineHelper) {
        builder->emitIndent();
        builder->appendFormat("u32 %s = ", lengthVar.c_str());
        emitPacketLength(builder);
        builder->endOfStatement(true);
    }

    if (!emittingOutlineHelper && shouldEmitTimestamp()) {
        builder->emitIndent();
        builder->appendFormat("u64 %s = ", timestampVar.c_str());
        emitTimestamp(builder);
        builder->endOfStatement(true);
    }
}

// =====================EBPFPnaParser=============================

static void collectParserTargets(const IR::Expression *select, std::set<cstring> &targets) {
    if (select == nullptr) return;
    if (auto pe = select->to<IR::PathExpression>()) {
        targets.insert(pe->path->name.name);
        return;
    }
    if (auto se = select->to<IR::SelectExpression>()) {
        for (auto sc : se->selectCases) {
            auto pe = sc->state->to<IR::PathExpression>();
            BUG_CHECK(pe != nullptr, "Expected a parser state path");
            targets.insert(pe->path->name.name);
        }
        return;
    }
    BUG("Unexpected parser select expression");
}

// A select without a default case targets the state HandleNoMatch synthesizes.
// A region treats it as a boundary, like reject, and the helper ends it with a
// label of its own.
bool EBPFPnaParser::setOutlineRange(cstring helper, cstring start, cstring end) {
    std::map<cstring, size_t> index;
    for (size_t i = 0; i < states.size(); i++) index[states[i]->state->name.name] = i;

    if (index.find(start) == index.end() || index.find(end) == index.end()) {
        ::P4::error(ErrorType::ERR_INVALID, "Outline range names unknown parser states %1% and %2%",
                    start, end);
        return false;
    }

    std::set<cstring> region;
    std::vector<cstring> work = {start};
    region.insert(start);
    while (!work.empty()) {
        cstring name = work.back();
        work.pop_back();
        auto it = index.find(name);
        BUG_CHECK(it != index.end(), "Unknown outlined parser state");
        auto src = states[it->second]->state;
        if (src->selectExpression == nullptr) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "Outlined parser state %1% has no explicit transition", name);
            return false;
        }
        std::set<cstring> targets;
        collectParserTargets(src->selectExpression, targets);
        for (auto target : targets) {
            if (target == end || target == IR::ParserState::reject || isNoMatchState(target) ||
                target == IR::ParserState::accept)
                continue;
            if (index.find(target) == index.end()) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED,
                            "Outlined parser state %1% transitions to unknown state %2%", name,
                            target);
                return false;
            }
            if (region.insert(target).second) work.push_back(target);
        }
    }

    bool reachesEnd = false;
    for (size_t i = 0; i < states.size(); i++) {
        auto src = states[i]->state;
        cstring srcName = src->name.name;
        bool srcInside = region.count(srcName) != 0;
        std::set<cstring> targets;
        collectParserTargets(src->selectExpression, targets);
        for (auto target : targets) {
            bool targetInside = region.count(target) != 0;
            if (srcInside) {
                if (target == end) {
                    reachesEnd = true;
                    continue;
                }
                if (targetInside || target == IR::ParserState::reject || isNoMatchState(target))
                    continue;
                if (target == IR::ParserState::accept) {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED,
                                "Outlined range cannot contain an accept transition");
                    return false;
                }
                ::P4::error(ErrorType::ERR_UNSUPPORTED,
                            "Outlined range transition leaves the region: %1% -> %2%", srcName,
                            target);
                return false;
            }
            if (targetInside && target != start) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED,
                            "Parser state %1% enters the outlined region at %2%; only START may be "
                            "an entry",
                            srcName, target);
                return false;
            }
        }
    }
    if (!reachesEnd) {
        ::P4::error(ErrorType::ERR_INVALID, "Outlined parser region %1%..%2% does not reach END",
                    start, end);
        return false;
    }

    ParserOutlineRegion newRegion;
    newRegion.helperName = helper;
    newRegion.startState = start;
    newRegion.endState = end;
    newRegion.states = region;
    outlineRegions.push_back(newRegion);
    outlinedStates.insert(region.begin(), region.end());
    return true;
}

// HandleNoMatch allocates its state with newName("noMatch"), so a program that
// declares a state of that name leaves the synthetic state renamed. What the
// state does identifies it: verify(false, error.NoMatch) then transition reject.
bool EBPFPnaParser::isNoMatchState(cstring name) const {
    for (auto *block : states) {
        if (block->state->name.name != name) continue;
        const auto &components = block->state->components;
        if (components.size() != 1) return false;
        auto *statement = components.at(0)->to<IR::MethodCallStatement>();
        if (statement == nullptr) return false;
        auto *call = statement->methodCall;
        auto *method = call->method->to<IR::PathExpression>();
        if (method == nullptr || method->path->name.name != IR::ParserState::verify) return false;
        if (call->arguments->size() != 2) return false;
        auto *value = call->arguments->at(0)->expression->to<IR::BoolLiteral>();
        if (value == nullptr || value->value) return false;
        auto *error = call->arguments->at(1)->expression->to<IR::Member>();
        if (error == nullptr) return false;
        return error->member.name == P4CoreLibrary::instance().noMatch.name;
    }
    return false;
}

bool PnaStateTranslationVisitor::preorder(const IR::ParserState *parserState) {
    auto *parser = this->parser->checkedTo<EBPFPnaParser>();
    cstring stateName = parserState->name.name;
    if (outlineRegion != nullptr || !parser->outlinedStates.count(stateName))
        return EBPF::PsaStateTranslationVisitor::preorder(parserState);

    auto *outline = parser->getOutlineRegion(stateName);
    if (outline == nullptr) return false;
    auto *program = parser->program;
    cstring entry = program->refMap->newName("outline_entry");
    cstring result = program->refMap->newName("outline_result");
    builder->emitIndent();
    builder->appendFormat("%s: {", stateName.c_str());
    builder->newline();
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendFormat("unsigned int %s = %s;", entry.c_str(), program->offsetVar.c_str());
    builder->newline();
    builder->emitIndent();
    if (outline->noHdr) {
        builder->appendFormat("unsigned int %s = %s(%s, %s, %s);", result.c_str(),
                              outline->helperName.c_str(), program->model.CPacketName.str(),
                              parser->user_metadata->name.name.c_str(), entry.c_str());
    } else {
        builder->appendFormat("unsigned int %s = %s(%s, %s, %s, %s);", result.c_str(),
                              outline->helperName.c_str(), program->model.CPacketName.str(),
                              parser->headers->name.name.c_str(),
                              parser->user_metadata->name.name.c_str(), entry.c_str());
    }
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%s = (%s >> 16) & 0x7fff;", program->errorVar.c_str(), result.c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%s = %s + (%s & 0xffff);", program->offsetVar.c_str(), entry.c_str(),
                          result.c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("if (%s & 0x80000000u) goto %s;", result.c_str(),
                          IR::ParserState::reject.c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%s = (u8 *)%s + BYTES(%s);", program->headerStartVar.c_str(),
                          program->packetStartVar.c_str(), program->offsetVar.c_str());
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("goto %s;", outline->endState.c_str());
    builder->newline();
    builder->decreaseIndent();
    builder->emitIndent();
    builder->append("}");
    builder->newline();
    return false;
}

EBPFPnaParser::EBPFPnaParser(const EBPF::EBPFProgram *program, const IR::ParserBlock *block,
                             const P4::TypeMap *typeMap)
    : EBPFPsaParser(program, block, typeMap) {
    visitor = new PnaStateTranslationVisitor(program->refMap, program->typeMap, this);
}

void EBPFPnaParser::emit(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->blockStart();
    EBPF::EBPFParser::emit(builder);
    builder->blockEnd(true);
}

void EBPFPnaParser::emitRejectState(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat("if (%s == 0) ", program->errorVar.c_str());
    builder->blockStart();
    builder->target->emitTraceMessage(
        builder, "Parser: Explicit transition to reject state, dropping packet..");
    builder->emitIndent();
    builder->appendFormat("return %s", builder->target->abortReturnCode().c_str());
    builder->endOfStatement(true);
    builder->blockEnd(true);
    builder->emitIndent();
    builder->appendFormat("hdrMd->parser_error = %s", program->errorVar.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("goto %s", IR::ParserState::accept.c_str());
    builder->endOfStatement(true);
}

// Declares a checksum instance the program instantiates and registers it, so
// the calls against it are translated. A checksum algorithm is a specialized
// type (Checksum<W>(A)), which getTypeName() does not name; the parser body and
// the deparser both declare these instances and have to agree.
static bool emitChecksumDeclaration(EBPF::CodeBuilder *builder, const EBPF::EBPFProgram *program,
                                    std::map<cstring, EBPF::EBPFChecksumPSA *> &checksums,
                                    const IR::Declaration_Instance *decl) {
    cstring name = decl->name.name;
    if (EBPF::EBPFObject::getTypeName(decl) == "InternetChecksum") {
        auto *instance = new EBPFInternetChecksumPNA(program, decl, name);
        checksums.emplace(name, instance);
        instance->emitVariables(builder);
        return true;
    }
    if (EBPF::EBPFObject::getSpecializedTypeName(decl) == "Checksum") {
        auto *instance = new EBPFCRCChecksumPNA(program, decl, name);
        checksums.emplace(name, instance);
        instance->emitVariables(builder);
        return true;
    }
    return false;
}

void EBPFPnaParser::emitDeclaration(EBPF::CodeBuilder *builder, const IR::Declaration *decl) {
    if (auto di = decl->to<IR::Declaration_Instance>()) {
        // An instance whose every use was outlined lives in the helper only.
        if (!emittingHelperInstance && outlinedInstances.count(di->name.name)) return;
        if (emitChecksumDeclaration(builder, program, checksums, di)) return;
    }

    EBPFParser::emitDeclaration(builder, decl);
}

namespace {

/// Renders an expression onto the current builder, keeping the PNA member
/// mapping used for the variable-size extract length.
class PnaMemberInspector : public EBPF::CodeGenInspector {
    const PnaStateTranslationVisitor *owner;

 public:
    PnaMemberInspector(const PnaStateTranslationVisitor *owner, P4::ReferenceMap *refMap,
                       P4::TypeMap *typeMap)
        : EBPF::CodeGenInspector(refMap, typeMap), owner(owner) {}

    bool preorder(const IR::Member *m) override {
        if (owner->emitPnaMember(builder, m)) return false;
        return EBPF::CodeGenInspector::preorder(m);
    }
};

}  // namespace

unsigned int PnaStateTranslationVisitor::compileExtractVarbits(const IR::Expression *expr,
                                                               const IR::StructField *field,
                                                               unsigned int bitoff,
                                                               EBPF::EBPFType *type,
                                                               const IR::Expression *varsize) {
    static const char *const wvar = "ebpf_varbits_width";
    static const char *const ovar = "ebpf_varbits_offset";
    int maxwidth;
    int w;
    cstring fieldName = field->name.name;
    auto program = state->parser->program;

    maxwidth = type->to<EBPF::IHasWidth>()->widthInBits();
    maxwidth >>= 3;
    if (bitoff & 7) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "Variable-size extract must be on a byte boundary");
        return 0;
    }
    builder->emitIndent();
    builder->blockStart();
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("u32 %s = ", wvar);
    PnaMemberInspector inspector(this, refMap, typeMap);
    inspector.copySubstitutions(this);
    inspector.copyPointerVariables(this);
    inspector.setBuilder(builder);
    varsize->apply(inspector);
    builder->append(";");
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("u32 %s;", ovar);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("if (%s & 7) ", wvar);
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("%s = ParserInvalidArgument;", program->errorVar.c_str());
    builder->newline();
    builder->emitIndent();
    builder->append("goto reject;");
    builder->newline();
    builder->blockEnd(true);
    builder->emitIndent();
    builder->appendFormat("%s >>= 3;", wvar);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("if ((u8*)%s < hdr_start + %s) ", program->packetEndVar.c_str(), wvar);
    builder->blockStart();
    builder->append("tooshort:;\n");
    builder->emitIndent();
    builder->appendFormat("%s = PacketTooShort;", program->errorVar.c_str());
    builder->newline();
    builder->emitIndent();
    builder->append("goto reject;");
    builder->newline();
    builder->blockEnd(true);
    builder->appendFormat(
        "#define ASSIGN(n) do { if ((u8 *)%s < %s + (n) + 1)\\\n"
        "                goto tooshort;\\\n"
        "            else\\\n"
        "                ",
        program->packetEndVar.c_str(), program->headerStartVar.c_str());
    visit(expr);
    builder->appendFormat(
        ".%s.data[(n)] = (u8)load_byte(%s,BYTES(%s)+(n));\\\n"
        "            } while (0)\n",
        fieldName.c_str(), program->packetStartVar.c_str(), program->offsetVar.c_str());
    builder->emitIndent();
    builder->appendFormat("switch (%s)", wvar);
    builder->newline();
    builder->emitIndent();
    builder->blockStart();
    for (w = maxwidth - 1; w >= 0; w--) {
        builder->emitIndent();
        builder->appendFormat("case %d: ASSIGN(%d);", w + 1, w);
        builder->newline();
    }
    builder->blockEnd(true);
    builder->append("#undef ASSIGN\n");
    builder->emitIndent();
    visit(expr);
    builder->appendFormat(".%s.curwidth = %s << 3;", fieldName.c_str(), wvar);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%s += %s << 3;", program->offsetVar.c_str(), wvar);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%s += %s;", program->headerStartVar.c_str(), wvar);
    builder->newline();
    builder->blockEnd(true);
    // See function header comment for why 0.
    return 0;
}

//  This code is similar to compileExtractField function in PsaStateTranslationVisitor.
//  Handled TC "macaddr" annotation.
unsigned int PnaStateTranslationVisitor::compileExtractField(const IR::Expression *expr,
                                                             const IR::StructField *field,
                                                             unsigned hdrOffsetBits,
                                                             EBPF::EBPFType *type,
                                                             const IR::Expression *varsize) {
    unsigned alignment = hdrOffsetBits % 8;
    auto width = type->to<EBPF::IHasWidth>();
    if (width == nullptr) return 0;
    unsigned widthToExtract = width->widthInBits();
    auto program = state->parser->program;
    cstring msgStr;
    cstring fieldName = field->name.name;

    if (type->is<EBPF::EBPFScalarType>() && type->as<EBPF::EBPFScalarType>().isvariable) {
        this->extractedVarbit = true;
        if (varsize == nullptr) assert(!"Impossible extract of varbits field with no size code");
    }

    if (varsize != nullptr) return compileExtractVarbits(expr, field, hdrOffsetBits, type, varsize);

    if (this->extractedVarbit) {
        builder->emitIndent();
        if (widthToExtract & 7)
            builder->appendFormat("if ((u8 *)%s < %s + BYTES(%s) + BYTES_ROUND_UP(%u)) ",
                                  program->packetEndVar.c_str(), program->packetStartVar.c_str(),
                                  program->offsetVar.c_str(), widthToExtract);
        else
            builder->appendFormat("if ((u8 *)%s < %s + BYTES(%s) + BYTES(%u)) ",
                                  program->packetEndVar.c_str(), program->packetStartVar.c_str(),
                                  program->offsetVar.c_str(), widthToExtract);
        builder->blockStart();
        builder->emitIndent();
        builder->appendFormat("%s = PacketTooShort;\n", program->errorVar.c_str());
        builder->emitIndent();
        builder->appendFormat("goto %s;\n", IR::ParserState::reject.c_str());
        builder->blockEnd(true);
    }

    bool noEndiannessConversion = false;
    if (const auto *anno = field->getAnnotation(ParseTCAnnotations::tcType)) {
        cstring value = anno->getExpr(0)->checkedTo<IR::StringLiteral>()->value;
        if (value == "macaddr" || value == "ipv4" || value == "ipv6") {
            noEndiannessConversion = true;
        } else if (value == "be16" || value == "be32" || value == "be64") {
            std::string sInt = value.substr(2).c_str();
            unsigned int width = std::stoi(sInt);
            if (widthToExtract != width) {
                ::P4::error("Width of the field doesn't match the annotation width. '%1%'", field);
            }
            noEndiannessConversion = true;
        }
    }
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    bool isPrimitive = tcTarget->isPrimitiveByteAligned(widthToExtract);

    msgStr = absl::StrFormat("Parser: extracting field %v", fieldName);
    builder->target->emitTraceMessage(builder, msgStr.c_str());

    if (widthToExtract == 0) {
        builder->emitIndent();
        visit(expr);
        builder->appendFormat(".%v = 0", fieldName);
        builder->endOfStatement(true);
        return 0;
    }

    // An outlined helper addresses the packet through a cursor that is bounded
    // at the region's entry, so it loads a field at a constant offset from the
    // header base instead of through the parser's running offset.
    auto emitLoadAddress = [&](unsigned fieldBits) {
        if (outlineRegion != nullptr)
            builder->appendFormat("%s, %u", program->headerStartVar.c_str(), fieldBits / 8);
        else
            builder->appendFormat("%v, BYTES(%v)", program->packetStartVar, program->offsetVar);
    };

    if (widthToExtract <= 64) {
        unsigned lastBitIndex = widthToExtract + alignment - 1;
        unsigned lastWordIndex = lastBitIndex / 8;
        unsigned wordsToRead = lastWordIndex + 1;
        BUG_CHECK(wordsToRead <= 9, "Unexpected scalar extraction size: %1% bytes", wordsToRead);
        unsigned loadSize;

        const char *helper = nullptr;
        if (wordsToRead <= 1) {
            helper = "load_byte";
            loadSize = 8;
        } else if (wordsToRead <= 2) {
            helper = "load_half";
            loadSize = 16;
        } else if (wordsToRead <= 4) {
            helper = "load_word";
            loadSize = 32;
        } else {
            helper = "load_dword";
            loadSize = 64;
        }

        // Number of field bits in the ninth byte, which load_dword does not read.
        unsigned tailBits = wordsToRead > 8 ? alignment + widthToExtract - loadSize : 0;
        unsigned shift = loadSize + tailBits - alignment - widthToExtract;
        builder->emitIndent();
        if (noEndiannessConversion) {
            builder->append("__builtin_memcpy(&");
            visit(expr);
            builder->appendFormat(".%v, %v + BYTES(%v), %d)", fieldName, program->packetStartVar,
                                  program->offsetVar, widthToExtract / 8);
        } else {
            if (!isPrimitive) {
                cstring storePrimitive =
                    widthToExtract < 32 ? "storePrimitive32"_cs : "storePrimitive64"_cs;
                builder->appendFormat("%v((u8 *)&", storePrimitive);
                visit(expr);
                builder->appendFormat(".%v, %d, (", fieldName, widthToExtract);
                type->emit(builder);
                builder->appendFormat(")((%s(", helper);
                emitLoadAddress(hdrOffsetBits);
                builder->append(")");
                if (shift != 0) builder->appendFormat(" >> %d", shift);
                builder->append(")");
                if (widthToExtract != loadSize) {
                    builder->append(" & EBPF_MASK(");
                    type->emit(builder);
                    builder->appendFormat(", %d)", widthToExtract);
                }
                builder->append("))");
            } else {
                // Only fields of 58 to 64 bits can span nine bytes, and all of those are primitive.
                visit(expr);
                builder->appendFormat(".%v = (", fieldName);
                type->emit(builder);
                builder->appendFormat(")(%s(%s(", tailBits != 0 ? "(" : "", helper);
                emitLoadAddress(hdrOffsetBits);
                builder->append(")");
                if (tailBits != 0) {
                    builder->appendFormat(" << %u) | (load_byte(", tailBits);
                    emitLoadAddress(hdrOffsetBits);
                    builder->appendFormat(" + 8) >> %u)", 8 - tailBits);
                }
                if (shift != 0) builder->appendFormat(" >> %d", shift);
                builder->append(")");
                if (widthToExtract != loadSize) {
                    builder->append(" & EBPF_MASK(");
                    type->emit(builder);
                    builder->appendFormat(", %d)", widthToExtract);
                }
                builder->append(")");
            }
        }
        builder->endOfStatement(true);
    } else {
        if (program->options.arch == "psa" && widthToExtract % 8 != 0) {
            // To explain the problem in error lets assume that we have bit<68> field with value:
            //   0x11223344556677889
            //                     ^ this digit will be parsed into a half of byte
            // Such fields are parsed into a table of bytes in network byte order, so possible
            // values in dataplane are (note the position of additional '0' at the end):
            //   0x112233445566778809
            //   0x112233445566778890
            // To correctly insert that padding, the length of field must be known, but tools like
            // nikss-ctl (and the nikss library) don't consume P4info.txt to have such knowledge.
            // There is also a bug in (de)parser causing such fields to be deparsed incorrectly.
            ::P4::error(
                ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                "%1%: fields wider than 64 bits must have a size multiple of 8 bits (1 byte) "
                "due to ambiguous padding in the LSB byte when the condition is not met",
                field);
        }

        // wide values; read all bytes one by one.
        unsigned shift;
        if (alignment == 0)
            shift = 0;
        else
            shift = 8 - alignment;

        const char *helper;
        if (shift == 0)
            helper = "load_byte";
        else
            helper = "load_half";
        auto bt = EBPF::EBPFTypeFactory::instance->create(IR::Type_Bits::get(8));
        unsigned bytes = ROUNDUP(widthToExtract, 8);
        for (unsigned i = 0; i < bytes; i++) {
            builder->emitIndent();
            visit(expr);
            builder->appendFormat(".%s[%d] = (", fieldName.c_str(), i);
            bt->emit(builder);
            builder->appendFormat(")((%s(%s, BYTES(%s) + %d) >> %d)", helper,
                                  program->packetStartVar.c_str(), program->offsetVar.c_str(), i,
                                  shift);

            if ((i == bytes - 1) && (widthToExtract % 8 != 0)) {
                builder->append(" & EBPF_MASK(");
                bt->emit(builder);
                builder->appendFormat(", %d)", widthToExtract % 8);
            }

            builder->append(")");
            builder->endOfStatement(true);
        }
    }

    builder->emitIndent();
    builder->appendFormat("%s += %d", program->offsetVar.c_str(), widthToExtract);
    builder->endOfStatement(true);

    // eBPF can pass 64 bits of data as one argument passed in 64 bit register,
    // so value of the field is printed only when it fits into that register
    if (widthToExtract <= 64) {
        cstring exprStr = expr->toString();
        if (auto member = expr->to<IR::Member>()) {
            if (auto pathExpr = member->expr->to<IR::PathExpression>()) {
                if (isPointerVariable(pathExpr->path->name.name)) {
                    exprStr = exprStr.replace(".", "->");
                }
            }
        }
        cstring tmp = absl::StrFormat("(unsigned long long) %v.%v", exprStr, fieldName);

        msgStr =
            absl::StrFormat("Parser: extracted %v=0x%%llx (%u bits)", fieldName, widthToExtract);
        builder->target->emitTraceMessage(builder, msgStr.c_str(), 1, tmp.c_str());
    } else {
        msgStr = absl::StrFormat("Parser: extracted %v (%u bits)", fieldName, widthToExtract);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
    }

    builder->newline();
    return 0;
}

bool PnaStateTranslationVisitor::emitPnaMember(EBPF::CodeBuilder *builder,
                                               const IR::Member *m) const {
    // The helper keeps a private copy of its region's cached metadata field, so
    // a reference to that field resolves to the copy rather than to the caller's
    // user metadata.
    if (outlineRegion != nullptr && outlineRegion->localField == m->member.name) {
        if (auto *path = m->expr->to<IR::PathExpression>()) {
            if (refMap->getDeclaration(path->path, true) == parser->user_metadata) {
                builder->append(outlineRegion->localName);
                return true;
            }
        }
    }
    if ((m->expr != nullptr) && (m->expr->type != nullptr)) {
        if (auto st = m->expr->type->to<IR::Type_Struct>()) {
            if (st->name == "pna_main_parser_input_metadata_t") {
                if (m->member.name == "input_port") {
                    builder->append("skb->ifindex");
                    return true;
                } else if (m->member.name == "vlan_present") {
                    builder->append("skb->vlan_present");
                    return true;
                } else if (m->member.name == "vlan_tci") {
                    builder->append("skb->vlan_tci");
                    return true;
                } else if (m->member.name == "vlan_proto") {
                    // skb->vlan_proto is a __be16; the P4 value is the
                    // tag protocol in host byte order.
                    builder->append("bpf_ntohs(skb->vlan_proto)");
                    return true;
                } else {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                                "%1%: this metadata field is not supported", m);
                    return true;
                }
            }
        }
    }
    if (auto *path = m->expr->to<IR::PathExpression>()) {
        if (state != nullptr && state->parser != nullptr) {
            auto *decl = state->parser->program->refMap->getDeclaration(path->path, true);
            if (decl == state->parser->packet) {
                builder->append(m->member);
                return true;
            }
        }
    }
    return false;
}

bool PnaStateTranslationVisitor::preorder(const IR::Member *m) {
    if (emitPnaMember(builder, m)) return false;
    return EBPF::CodeGenInspector::preorder(m);
}

bool PnaStateTranslationVisitor::preorder(const IR::PathExpression *path) {
    if (outlineRegion != nullptr) {
        // A transition to the region's END, or to the parser's no-match state,
        // leaves the helper instead of branching inside it. Only a name that
        // resolves to a parser state is a transition; the same spelling can be
        // a header parameter or a field of one.
        auto *declaration = refMap->getDeclaration(path->path);
        if (declaration != nullptr && declaration->is<IR::ParserState>()) {
            cstring target = path->path->name.name;
            if (target == outlineRegion->endState) {
                builder->append(outlineRegion->doneLabel);
                return false;
            }
            if (auto *pnaParser = parser->to<EBPFPnaParser>()) {
                if (pnaParser->isNoMatchState(target)) {
                    builder->append(outlineRegion->noMatchLabel);
                    return false;
                }
            }
        }
    }
    return EBPF::CodeGenInspector::preorder(path);
}

bool PnaStateTranslationVisitor::preorder(const IR::AssignmentStatement *statement) {
    auto ltype = typeMap->getType(statement->left);

    if (auto mce = statement->right->to<IR::MethodCallExpression>()) {
        auto mi = P4::MethodInstance::resolve(mce, state->parser->program->refMap,
                                              state->parser->program->typeMap);
        auto extMethod = mi->to<P4::ExternMethod>();
        if (extMethod == nullptr) BUG("Unhandled method %1%", mce);

        auto decl = extMethod->object;
        if (decl == state->parser->packet) {
            if (extMethod->method->name.name == p4lib.packetIn.lookahead.name) {
                compileLookahead(statement->left);
                return false;
            } else if (extMethod->method->name.name == p4lib.packetIn.length.name) {
                builder->emitIndent();
                emitTCAssignmentEndianessConversion(ltype, statement->left, statement->right,
                                                    nullptr);
                builder->endOfStatement();
                return false;
            }
        }
    }

    builder->emitIndent();
    emitTCAssignmentEndianessConversion(ltype, statement->left, statement->right, nullptr);
    builder->endOfStatement();
    return false;
}

void PnaStateTranslationVisitor::compileLookahead(const IR::Expression *destination) {
    cstring msgStr = absl::StrFormat("Parser: lookahead for %v %v",
                                     state->parser->typeMap->getType(destination), destination);
    builder->target->emitTraceMessage(builder, msgStr.c_str());

    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("u8* %s_save = %s", state->parser->program->headerStartVar.c_str(),
                          state->parser->program->headerStartVar.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("unsigned %s_save = %s", state->parser->program->offsetVar.c_str(),
                          state->parser->program->offsetVar.c_str());
    builder->endOfStatement(true);
    compileExtract(destination);
    builder->emitIndent();
    builder->appendFormat("%s = %s_save", state->parser->program->headerStartVar.c_str(),
                          state->parser->program->headerStartVar.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("%s = %s_save", state->parser->program->offsetVar.c_str(),
                          state->parser->program->offsetVar.c_str());
    builder->endOfStatement(true);
    builder->blockEnd(true);
}

/*
 * Advancing the packet offset pointer is complicated by the presence
 *  of variable-sized fields.
 *
 * Doing it right would mean changing a lot of code, because code
 *  generation is shot through with the assumption that we know the
 *  offset of each field at p4c time.  But the major use case for
 *  varbit extract is IPv4 options, so we can get away with requiring
 *  that (a) we have at most one varbit and (b) it is last.  Under
 *  those assumptions, we can still know the starting offset of each
 *  field at p4c time.
 *
 * It's tempting to just not advance the packet offset at all after a
 *  variable-sized extract.  That works for a single extract, but
 *  breaks if the parser code does another extract after a
 *  variable-sized extract.  So, instead, we generate an advance just
 *  before extracting a variable-sized field, and have the varbit
 *  extract code generate another advance internally (arguably we
 *  should do it here, but in the generated code the variable that
 *  holds the field size has gone out of scope by the time we regain
 *  control).  We then suppress the usual trailing advance after a
 *  varbit extract.
 */
void PnaStateTranslationVisitor::compileExtract(const IR::Expression *dest,
                                                const IR::Expression *varsize) {
    cstring msgStr;
    auto type = state->parser->typeMap->getType(dest);
    auto ht = type->to<IR::Type_StructLike>();
    if (ht == nullptr) {
        error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "Cannot extract to a non-struct type %1%",
              dest);
        return;
    }

    auto program = state->parser->program;
    unsigned int minw;
    unsigned int maxw;
    /*
     * We expect all headers to start on a byte boundary.  This means they
     *  must all be an integral number of bytes.
     */
    if (ht->variable()) {
        minw = ht->min_width_bits();
        maxw = ht->max_width_bits();
        if (minw & 7) {
            error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                  "Header %1% min size %2% is not a multiple of 8 bits.", dest, minw);
            return;
        }
        if (maxw & 7) {
            error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                  "Header %1% max size %2% is not a multiple of 8 bits.", dest, maxw);
            return;
        }
    } else {
        minw = ht->width_bits();
        if (minw & 7) {
            error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                  "Header %1% size %2% is not a multiple of 8 bits.", dest, minw);
            return;
        }
        if (!this->extractedVarbit) {
            builder->emitIndent();
            builder->appendFormat("if ((u8 *)%s < %s + BYTES(%u)) ", program->packetEndVar.c_str(),
                                  program->headerStartVar.c_str(), minw);
            builder->blockStart();
            builder->emitIndent();
            builder->appendFormat("%s = PacketTooShort;\n", program->errorVar.c_str());
            builder->emitIndent();
            builder->append("goto reject;\n");
            builder->blockEnd(true);
        }
        maxw = minw;
    }

    // to load some fields the compiler will use larger words
    // than actual width of a field (e.g. 48-bit field loaded using load_dword())
    // we must ensure that the larger word is not outside of packet buffer.
    // FIXME: this can fail if a packet does not contain additional payload after header.
    //  However, we don't have better solution in case of using load_X functions to parse packet.
    // TODO: consider using a collection of smaller widths.
    unsigned curr_padding = 0;
    for (auto f : ht->fields) {
        auto ftype = state->parser->typeMap->getType(f);
        auto etype = EBPF::EBPFTypeFactory::instance->create(ftype);
        if (etype->is<EBPF::EBPFScalarType>()) {
            auto scalarType = etype->to<EBPF::EBPFScalarType>();
            unsigned readWordSize = scalarType->alignment() * 8;
            unsigned unaligned = scalarType->widthInBits() % readWordSize;
            unsigned padding = readWordSize - unaligned;
            if (padding == readWordSize) padding = 0;
            if (scalarType->widthInBits() + padding >= curr_padding) {
                curr_padding = padding;
            }
        }
    }

    msgStr = absl::StrFormat("Parser: extracting header %v", dest);
    builder->target->emitTraceMessage(builder, msgStr.c_str());
    builder->newline();

    unsigned hdrOffsetBits = 0;
    /*
     * Some of the tests in this loop appear to be can't-happens.  For
     *  example, when varsize is not nil, there appears to be code
     *  elsewhere which (a) requires at least one varbit field in the
     *  header struct and (b) forbids multiple varbit fields in a header,
     *  so we will have exactly one varbit field.  I'm leaving the tests
     *  in for three reasons: (1) for the cases which aren't
     *	can't-happens, (2) for the sake of firewalling in case code
     *	elsewhere changes such that the can't-happens actually can
     *	happen, and (3) in case I made a mistake thinking code
     *	elsewhere always excludes some condition.
     */
    bool had_varbit;
    had_varbit = false;
    for (auto f : ht->fields) {
        if (had_varbit) {
            error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                  "varbit<> members must not be followed by another member");
            return;
        }
        auto ftype = state->parser->typeMap->getType(f);
        const IR::Expression *sizecode = nullptr;
        if (ftype->variable()) {
            if (varsize == nullptr) {
                error(ErrorType::ERR_INVALID,
                      "Extract to a header with a variable member requires two-argument extract()");
                return;
            } else {
                sizecode = varsize;
                had_varbit = true;
            }
        }
        auto etype = EBPF::EBPFTypeFactory::instance->create(ftype);
        auto et = etype->to<EBPF::IHasWidth>();
        if (et == nullptr) {
            error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "Headers must use defined-width types: %1%",
                  f);
            return;
        }
        if (sizecode) {
            builder->emitIndent();
            builder->appendFormat("%s += BYTES(%u);\n", program->headerStartVar.c_str(),
                                  hdrOffsetBits);
        }
        unsigned int advance = compileExtractField(dest, f, hdrOffsetBits, etype, sizecode);
        hdrOffsetBits += advance ? advance : et->widthInBits();
    }
    builder->newline();

    if (ht->is<IR::Type_Header>()) {
        builder->emitIndent();
        visit(dest);
        builder->appendLine(".ebpf_valid = 1;");
    }

    if (!had_varbit) {
        builder->emitIndent();
        builder->appendFormat("%s += BYTES(%u);", program->headerStartVar.c_str(), minw);
        builder->newline();
    }

    msgStr = absl::StrFormat("Parser: extracted %v", dest);
    builder->target->emitTraceMessage(builder, msgStr.c_str());

    builder->newline();
}

bool PnaStateTranslationVisitor::preorder(const IR::SelectCase *selectCase) {
    unsigned width = EBPF::EBPFInitializerUtils::ebpfTypeWidth(typeMap, selectCase->keyset);
    bool scalar = EBPF::EBPFScalarType::generatesScalar(width);
    auto ebpfType = EBPF::EBPFTypeFactory::instance->create(selectType);
    unsigned selectWidth = 0;
    if (ebpfType->is<EBPF::EBPFScalarType>()) {
        selectWidth = ebpfType->to<EBPF::EBPFScalarType>()->implementationWidthInBits();
    }
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    bool isPrimitive = tcTarget->isPrimitiveByteAligned(selectWidth);

    builder->emitIndent();
    if (auto pe = selectCase->keyset->to<IR::PathExpression>()) {
        builder->append("if (");
        cstring pvsName = pe->path->name.name;
        auto pvs = state->parser->getValueSet(pvsName);
        if (pvs) pvs->emitLookup(builder);
        builder->append(" != NULL)");
    } else if (auto mask = selectCase->keyset->to<IR::Mask>()) {
        if (scalar) {
            if (!isPrimitive) {
                cstring getPrimitive = selectWidth < 32 ? "getPrimitive32"_cs : "getPrimitive64"_cs;
                builder->appendFormat("if ((%v((u8 *)%v, %d)", getPrimitive, selectValue,
                                      selectWidth);
            } else {
                builder->appendFormat("if ((%v", selectValue);
            }
            builder->append(" & ");
            visit(mask->right);
            builder->append(") == (");
            visit(mask->left);
            builder->append(" & ");
            visit(mask->right);
            builder->append("))");
        } else {
            unsigned bytes = ROUNDUP(width, 8);
            bool first = true;
            cstring hex = EBPF::EBPFInitializerUtils::genHexStr(
                mask->right->to<IR::Constant>()->value, width, mask->right);
            cstring value = EBPF::EBPFInitializerUtils::genHexStr(
                mask->left->to<IR::Constant>()->value, width, mask->left);
            builder->append("if (");
            for (unsigned i = 0; i < bytes; ++i) {
                if (!first) {
                    builder->append(" && ");
                }
                builder->appendFormat("((%v[%u] & 0x%v)", selectValue, i, hex.substr(2 * i, 2));
                builder->append(" == ");
                builder->appendFormat("(%v & %v))", value.substr(2 * i, 2), hex.substr(2 * i, 2));
                first = false;
            }
            builder->append(") ");
        }
    } else {
        if (!isPrimitive) {
            cstring getPrimitive = selectWidth < 32 ? "getPrimitive32"_cs : "getPrimitive64"_cs;
            builder->appendFormat("if (%v((u8 *)%v, %d)", getPrimitive, selectValue, selectWidth);
        } else {
            builder->appendFormat("if (%v", selectValue);
        }
        builder->append(" == ");
        visit(selectCase->keyset);
        builder->append(")");
    }
    builder->append("goto ");
    visit(selectCase->state);
    builder->endOfStatement(true);
    return false;
}

bool PnaStateTranslationVisitor::preorder(const IR::SelectExpression *expression) {
    BUG_CHECK(expression->select->components.size() == 1, "%1%: tuple not eliminated in select",
              expression->select);
    selectValue = state->parser->program->refMap->newName("select");
    selectType = state->parser->program->typeMap->getType(expression->select, true);
    if (auto list = selectType->to<IR::Type_List>()) {
        BUG_CHECK(list->components.size() == 1, "%1% list type with more than 1 element", list);
        selectType = list->components.at(0);
    }
    auto etype = EBPF::EBPFTypeFactory::instance->create(selectType);
    builder->emitIndent();
    etype->declare(builder, selectValue, false);
    builder->endOfStatement(true);

    builder->emitIndent();
    emitTCAssignmentEndianessConversion(selectType, nullptr, expression->select->components.at(0),
                                        selectValue);
    builder->endOfStatement();
    builder->newline();

    // Init value_sets
    for (auto e : expression->selectCases) {
        if (e->keyset->is<IR::PathExpression>()) {
            cstring pvsName = e->keyset->to<IR::PathExpression>()->path->name.name;
            cstring pvsKeyVarName = state->parser->program->refMap->newName(pvsName + "_key");
            auto pvs = state->parser->getValueSet(pvsName);
            if (pvs != nullptr)
                pvs->emitKeyInitializer(builder, expression, pvsKeyVarName);
            else
                ::P4::error(ErrorType::ERR_UNKNOWN, "%1%: expected a value_set instance",
                            e->keyset);
        }
    }

    for (auto e : expression->selectCases) visit(e);

    builder->emitIndent();
    builder->appendFormat("else goto %s;", IR::ParserState::reject.c_str());
    builder->newline();
    return false;
}

void PnaStateTranslationVisitor::processMethod(const P4::ExternMethod *ext) {
    auto externName = ext->originalExternType->name.name;
    auto expression = ext->expr;
    auto decl = ext->object;

    if (externName == "Checksum" || externName == "InternetChecksum") {
        auto instance = ext->object->getName().name;
        auto method = ext->method->getName().name;
        parser->getChecksum(instance)->processMethod(builder, method, ext->expr, this);
        return;
    }

    if (decl == state->parser->packet) {
        if (ext->method->name.name == p4lib.packetIn.extract.name) {
            switch (expression->arguments->size()) {
                case 1:
                    compileExtract(expression->arguments->at(0)->expression);
                    break;
                case 2:
                    compileExtract(expression->arguments->at(0)->expression,
                                   expression->arguments->at(1)->expression);
                    break;
                default:
                    error(ErrorType::ERR_UNEXPECTED, "extract() with unexpected arg count %1%",
                          expression->arguments->size());
                    break;
            }

            return;
        } else if (ext->method->name.name == p4lib.packetIn.length.name) {
            // The helper is handed the packet descriptor itself, so the length
            // is read where the program reads it; only the parser body has the
            // pipeline's pkt_len cache.
            if (outlineRegion != nullptr)
                builder->append(builder->target->dataLength(
                    cstring(state->parser->program->model.CPacketName.str())));
            else
                builder->append(state->parser->program->lengthVar);
            return;
        } else if (ext->method->name.name == p4lib.packetIn.advance.name) {
            auto program = state->parser->program;
            auto argument = expression->arguments->at(0)->expression;
            auto advance = program->refMap->newName("advance_bits");
            builder->emitIndent();
            builder->blockStart();
            builder->emitIndent();
            builder->appendFormat("u32 %s = ", advance.c_str());
            visit(argument);
            builder->endOfStatement(true);
            builder->emitIndent();
            builder->appendFormat("if ((%s & 7) || %s > (0xffffffffU - %s)) ", advance.c_str(),
                                  advance.c_str(), program->offsetVar.c_str());
            builder->blockStart();
            builder->emitIndent();
            builder->appendFormat("%s = ParserInvalidArgument;", program->errorVar.c_str());
            builder->newline();
            builder->emitIndent();
            builder->appendLine("goto reject;");
            builder->blockEnd(true);
            builder->emitIndent();
            builder->appendFormat("if ((u8 *)%s < %s + BYTES(%s)) ", program->packetEndVar.c_str(),
                                  program->headerStartVar.c_str(), advance.c_str());
            builder->blockStart();
            builder->emitIndent();
            builder->appendFormat("%s = PacketTooShort;", program->errorVar.c_str());
            builder->newline();
            builder->emitIndent();
            builder->appendLine("goto reject;");
            builder->blockEnd(true);
            builder->emitIndent();
            builder->appendFormat("%s += %s;", program->offsetVar.c_str(), advance.c_str());
            builder->newline();
            builder->emitIndent();
            builder->appendFormat("%s = (u8 *)%s + BYTES(%s);", program->headerStartVar.c_str(),
                                  program->packetStartVar.c_str(), program->offsetVar.c_str());
            builder->newline();
            builder->blockEnd(true);
            return;
        }
        BUG("Unhandled packet method %1%", expression->method);
    }

    error(ErrorType::ERR_UNEXPECTED, "Unexpected extern method call in parser %1%", expression);
}

// =====================EBPFTablePNA=============================
void EBPFTablePNA::emitKeyType(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat("struct __attribute__((__packed__)) %s ", keyTypeName.c_str());
    builder->blockStart();

    PnaCodeGenInspector commentGen(program->refMap, program->typeMap);
    commentGen.setBuilder(builder);

    unsigned int structAlignment = 8;  // by default

    builder->emitIndent();
    builder->appendLine("u32 keysz;");
    builder->emitIndent();
    builder->appendLine("u32 maskid;");

    if (keyGenerator != nullptr) {
        for (auto c : keyGenerator->keyElements) {
            auto mtdecl = program->refMap->getDeclaration(c->matchType->path, true);
            auto matchType = mtdecl->getNode()->checkedTo<IR::Declaration_ID>();

            if (!isMatchTypeSupported(matchType)) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED, "Match of type %1% not supported",
                            c->matchType);
            }

            auto ebpfType = ::P4::get(keyTypes, c);
            cstring fieldName = ::P4::get(keyFieldNames, c);

            if (ebpfType->is<EBPF::EBPFScalarType>() &&
                ebpfType->as<EBPF::EBPFScalarType>().alignment() > structAlignment) {
                structAlignment = 8;
            }

            builder->emitIndent();
            ebpfType->declare(builder, fieldName, false);

            builder->append("; /* ");
            c->expression->apply(commentGen);
            builder->append(" */");
            builder->newline();
        }
    }

    builder->blockEnd(false);
    builder->appendFormat(" __attribute__((aligned(%d)))", structAlignment);
    builder->endOfStatement(true);

    if (isTernaryTable()) {
        // generate mask key
        builder->emitIndent();
        builder->appendFormat("#define MAX_%v_MASKS %u", keyTypeName.toUpper(),
                              program->options.maxTernaryMasks);
        builder->newline();

        builder->emitIndent();
        builder->appendFormat("struct %s_mask ", keyTypeName.c_str());
        builder->blockStart();

        builder->emitIndent();
        builder->appendFormat("__u8 mask[sizeof(struct %s)];", keyTypeName.c_str());
        builder->newline();

        builder->blockEnd(false);
        builder->appendFormat(" __attribute__((aligned(%d)))", structAlignment);
        builder->endOfStatement(true);
    }
}

void EBPFTablePNA::emitValueType(EBPF::CodeBuilder *builder) {
    emitValueActionIDNames(builder);

    // a type-safe union: a struct with a tag and an union
    builder->emitIndent();
    builder->appendFormat("struct __attribute__((__packed__)) %s ", valueTypeName.c_str());
    builder->blockStart();

    emitValueStructStructure(builder);

    builder->blockEnd(false);
    builder->endOfStatement(true);
}

void EBPFTablePNA::emitValueStructStructure(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->append("unsigned int action;");
    builder->newline();

    builder->emitIndent();
    builder->append("u32 hit:1,");
    builder->newline();

    builder->emitIndent();
    builder->append("is_default_miss_act:1,");
    builder->newline();

    builder->emitIndent();
    builder->append("is_default_hit_act:1;");
    builder->newline();

    builder->emitIndent();
    builder->append("union ");
    builder->blockStart();

    // Declare NoAction data structure at the beginning as it has reserved id 0
    builder->emitIndent();
    builder->appendLine("struct {");
    builder->emitIndent();
    builder->append("} _NoAction");
    builder->endOfStatement(true);

    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->checkedTo<IR::P4Action>();
        if (action->name.originalName == P4::P4CoreLibrary::instance().noAction.name) continue;
        cstring name = EBPF::EBPFObject::externalName(action);
        emitActionArguments(builder, action, name);
    }

    builder->blockEnd(false);
    builder->spc();
    builder->appendLine("u;");
}

cstring EBPFTablePNA::p4ActionToActionIDName(const IR::P4Action *action) const {
    cstring actionName = EBPFObject::externalName(action);
    cstring tableInstance = dataMapName;
    return absl::StrFormat("%v_ACT_%v", tableInstance.toUpper(), actionName.toUpper());
}

void EBPFTablePNA::emitActionArguments(EBPF::CodeBuilder *builder, const IR::P4Action *action,
                                       cstring name) {
    builder->emitIndent();
    if (action->parameters->empty())
        builder->append("struct ");
    else
        builder->append("struct __attribute__((__packed__)) ");
    builder->blockStart();

    for (auto p : action->parameters->getEnumerator()) {
        builder->emitIndent();
        auto type = EBPF::EBPFTypeFactory::instance->create(p->type);
        type->declare(builder, p->externalName(), false);
        builder->endOfStatement(true);
    }

    builder->blockEnd(false);
    builder->spc();
    builder->append(name);
    builder->endOfStatement(true);
}

void EBPFTablePNA::emitAction(EBPF::CodeBuilder *builder, cstring valueName,
                              cstring actionRunVariable) {
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine("/* run action */");
    builder->emitIndent();
    builder->appendFormat("switch (%s->action) ", valueName.c_str());
    builder->blockStart();
    bool noActionGenerated = false;

    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->checkedTo<IR::P4Action>();
        if (action->name.originalName == P4::P4CoreLibrary::instance().noAction.name)
            noActionGenerated = true;
        cstring name = EBPF::EBPFObject::externalName(action), msgStr, convStr;
        builder->emitIndent();
        cstring actionName = p4ActionToActionIDName(action);
        builder->appendFormat("case %v: ", actionName);
        builder->newline();
        builder->increaseIndent();

        msgStr = absl::StrFormat("Control: executing action %v", name);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
        for (auto param : *(action->parameters)) {
            auto etype = EBPF::EBPFTypeFactory::instance->create(param->type);
            unsigned width = etype->as<EBPF::IHasWidth>().widthInBits();

            if (width <= 64) {
                convStr =
                    absl::StrFormat("(unsigned long long) (%v->u.%v.%v)", valueName, name, param);
                msgStr = absl::StrFormat("Control: param %v=0x%%llx (%d bits)", param, width);
                builder->target->emitTraceMessage(builder, msgStr.c_str(), 1, convStr.c_str());
            } else {
                msgStr = absl::StrFormat("Control: param %v (%d bits)", param, width);
                builder->target->emitTraceMessage(builder, msgStr.c_str());
            }
        }
        bool generateDefaultMissCode = false;
        bool generateDefaultHitCode = false;
        for (auto tbl : tcIR->tcPipeline->tableDefs) {
            if (tbl->getTableName() == table->container->name.originalName) {
                if (tbl->isTcMayOverrideMiss) {
                    cstring defaultActionName = tbl->defaultMissAction->getActionName();
                    defaultActionName = defaultActionName.substr(
                        defaultActionName.find('/') - defaultActionName.begin() + 1,
                        defaultActionName.size());
                    if (defaultActionName == action->name.originalName)
                        generateDefaultMissCode = true;
                }
                if (tbl->isTcMayOverrideHit) {
                    cstring defaultActionName = tbl->defaultHitAction->getActionName();
                    defaultActionName = defaultActionName.substr(
                        defaultActionName.find('/') - defaultActionName.begin() + 1,
                        defaultActionName.size());
                    if (defaultActionName == action->name.originalName)
                        generateDefaultHitCode = true;
                }
            }
        }
        if (generateDefaultMissCode || generateDefaultHitCode) {
            builder->emitIndent();
            builder->appendFormat("{");
            builder->newline();
            builder->increaseIndent();

            builder->emitIndent();
            if (generateDefaultMissCode)
                builder->appendFormat("if (%s->is_default_miss_act) ", valueName.c_str());
            else if (generateDefaultHitCode)
                builder->appendFormat("if (%s->is_default_hit_act) ", valueName.c_str());
            builder->newline();

            builder->emitIndent();
            auto defaultVisitor = createActionTranslationVisitor(valueName, program, action, true);
            defaultVisitor->setBuilder(builder);
            defaultVisitor->copySubstitutions(codeGen);
            defaultVisitor->copyPointerVariables(codeGen);
            action->apply(*defaultVisitor);
            builder->newline();

            builder->emitIndent();
            builder->appendFormat("else");
            builder->newline();

            builder->emitIndent();
            auto visitor = createActionTranslationVisitor(valueName, program, action, false);
            visitor->setBuilder(builder);
            visitor->copySubstitutions(codeGen);
            visitor->copyPointerVariables(codeGen);
            action->apply(*visitor);
            builder->newline();

            builder->decreaseIndent();
            builder->emitIndent();
            builder->appendFormat("}");
            builder->newline();
        } else {
            builder->emitIndent();
            auto visitor = createActionTranslationVisitor(valueName, program, action, false);
            visitor->setBuilder(builder);
            visitor->copySubstitutions(codeGen);
            visitor->copyPointerVariables(codeGen);
            action->apply(*visitor);
            builder->newline();
        }

        builder->emitIndent();
        builder->appendLine("break;");
        builder->decreaseIndent();
    }
    if (!noActionGenerated) {
        cstring noActionName = P4::P4CoreLibrary::instance().noAction.name;
        cstring tableInstance = dataMapName;
        cstring actionName =
            absl::StrFormat("%v_ACT_%v", tableInstance.toUpper(), noActionName.toUpper());
        builder->emitIndent();
        builder->appendFormat("case %v: ", actionName);
        builder->newline();
        builder->increaseIndent();
        builder->emitIndent();
        builder->blockStart();
        builder->blockEnd(true);
        builder->emitIndent();
        builder->appendLine("break;");
        builder->decreaseIndent();
    }

    builder->blockEnd(true);

    if (!actionRunVariable.isNullOrEmpty()) {
        builder->emitIndent();
        builder->appendFormat("%s = %s->action", actionRunVariable.c_str(), valueName.c_str());
        builder->endOfStatement(true);
    }

    builder->blockEnd(false);
    builder->appendFormat(" else ");
    builder->blockStart();
    builder->blockEnd(true);
}

void EBPFTablePNA::emitInitializer(EBPF::CodeBuilder *builder) {
    // Do not emit initializer when table implementation is provided, because it is not supported.
    // Error for such case is printed when adding implementation to a table.
    if (implementation == nullptr) {
        emitDefaultActionStruct(builder);
        this->emitConstEntriesInitializer(builder);
    }
}

void EBPFTablePNA::emitDefaultActionStruct(EBPF::CodeBuilder *builder) {
    const IR::P4Table *t = table->container;
    const IR::Expression *defaultAction = t->getDefaultAction();
    auto actionName = getActionNameExpression(defaultAction);
    CHECK_NULL(actionName);
    if (actionName->path->name.originalName != P4::P4CoreLibrary::instance().noAction.name) {
        auto value = program->refMap->newName("value");
        emitTableValue(builder, defaultAction, value);
    }
}

void EBPFTablePNA::emitValueActionIDNames(EBPF::CodeBuilder *builder) {
    // create type definition for action
    builder->emitIndent();
    bool noActionGenerated = false;
    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->checkedTo<IR::P4Action>();
        if (action->name.originalName == P4::P4CoreLibrary::instance().noAction.name)
            noActionGenerated = true;
        unsigned int action_idx = tcIR->getActionId(tcIR->externalName(action));
        builder->emitIndent();
        builder->appendFormat("#define %v %d", p4ActionToActionIDName(action), action_idx);
        builder->newline();
    }
    if (!noActionGenerated) {
        cstring noActionName = P4::P4CoreLibrary::instance().noAction.name;
        cstring tableInstance = dataMapName;
        cstring actionName =
            absl::StrFormat("%v_ACT_%v", tableInstance.toUpper(), noActionName.toUpper());
        unsigned int action_idx = tcIR->getActionId(noActionName);
        builder->emitIndent();
        builder->appendFormat("#define %v %d", actionName, action_idx);
        builder->newline();
    }
    builder->emitIndent();
}

void EBPFTablePNA::initDirectCounters() {
    EBPFTablePNADirectCounterPropertyVisitor visitor(this);
    visitor.visitTableProperty();
}

void EBPFTablePNA::initDirectMeters() {
    EBPFTablePNADirectMeterPropertyVisitor visitor(this);
    visitor.visitTableProperty();
}

// =====================IngressDeparserPNA=============================
bool IngressDeparserPNA::build() {
    auto pl = controlBlock->container->type->applyParams;

    if (pl->size() != 4) {
        ::P4::error(ErrorType::ERR_EXPECTED, "Expected deparser to have exactly 4 parameters");
        return false;
    }

    auto it = pl->parameters.begin();
    packet_out = *it;
    headers = *(it + 1);
    user_metadata = *(it + 2);

    auto ht = program->typeMap->getType(headers);
    if (ht == nullptr) {
        return false;
    }
    headerType = EBPF::EBPFTypeFactory::instance->create(ht);

    return true;
}

void IngressDeparserPNA::emitPreDeparser(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    CHECK_NULL(program);
    auto pipeline = program->checkedTo<EBPF::EBPFPipeline>();
    builder->appendFormat("if (%v->drop) ", pipeline->compilerGlobalMetadata);
    builder->blockStart();
    builder->target->emitTraceMessage(builder, "PreDeparser: dropping packet..");
    builder->emitIndent();
    builder->appendFormat("return %s;\n", builder->target->abortReturnCode().c_str());
    builder->blockEnd(true);
}

void IngressDeparserPNA::outlineDeparserHeaders(EBPF::CodeBuilder *builder) {
    if (headersOutlined || !tcOptions.outlineDeparser) return;
    headersOutlined = true;

    auto headerType = program->typeMap->getType(headers, true);
    auto headerStruct = headerType == nullptr ? nullptr : headerType->to<IR::Type_StructLike>();
    BUG_CHECK(headerStruct != nullptr, "Deparser header type is not a struct");
    std::map<cstring, const IR::Type *> fieldTypes;
    for (auto field : headerStruct->fields) fieldTypes[field->name.name] = field->type;

    auto temp = new EBPF::CodeBuilder(builder->target);
    auto hdrEmitTranslator = new DeparserHdrEmitTranslatorPNA(this);
    hdrEmitTranslator->setBuilder(temp);
    hdrEmitTranslator->copyPointerVariables(codeGen);
    hdrEmitTranslator->substitute(this->headers, this->parserHeaders);
    controlBlock->container->body->apply(*hdrEmitTranslator);
    std::string code = temp->toString();

    // The emitted code names the headers after the parser's parameter, which
    // the program may have called anything.
    CHECK_NULL(parserHeaders);
    std::string hdrName = parserHeaders->name.name.c_str();
    const std::regex blockRe("(^[ \\t]*)if \\(" + hdrName + "->([A-Za-z_]\\w*)\\.ebpf_valid\\) \\{",
                             std::regex::multiline);
    struct Block {
        size_t start;
        size_t open;
        size_t close;
        std::string indent;
        cstring field;
    };
    std::vector<Block> blocks;
    for (std::sregex_iterator it(code.begin(), code.end(), blockRe), end; it != end; ++it) {
        Block b;
        b.start = it->position();
        b.indent = (*it)[1].str();
        b.field = cstring((*it)[2].str());
        b.open = code.find('{', b.start + it->length() - 1);
        BUG_CHECK(b.open != std::string::npos, "No opening brace in deparser block");
        int depth = 0;
        b.close = std::string::npos;
        for (size_t i = b.open; i < code.size(); i++) {
            if (code[i] == '{')
                depth++;
            else if (code[i] == '}') {
                depth--;
                if (depth == 0) {
                    b.close = i;
                    break;
                }
            }
        }
        BUG_CHECK(b.close != std::string::npos, "Unterminated deparser block");
        blocks.push_back(b);
    }

    std::vector<std::string> helpers;
    for (auto it = blocks.rbegin(); it != blocks.rend(); ++it) {
        auto &b = *it;
        auto typeIt = fieldTypes.find(b.field);
        BUG_CHECK(typeIt != fieldTypes.end(), "Unknown deparser header field %1%", b.field);
        auto *st = typeIt->second->to<IR::Type_StructLike>();
        BUG_CHECK(st != nullptr, "Deparser field %1% is not a header", b.field);
        cstring typeName = st->name.name;
        cstring helperName = outlinedHelperNames.count(typeName)
                                 ? outlinedHelperNames[typeName]
                                 : program->refMap->newName(cstring(
                                       std::string("p4tc_deparser_emit_") + typeName.c_str()));
        if (!outlinedHelperNames.count(typeName)) {
            outlinedHelperNames[typeName] = helperName;
            std::string body = code.substr(b.open + 1, b.close - b.open - 1);
            std::string fieldRef = hdrName + "->" + std::string(b.field.c_str());
            size_t p = 0;
            while ((p = body.find(fieldRef, p)) != std::string::npos) {
                body.replace(p, fieldRef.size(), "header");
                p += strlen("header");
            }
            p = 0;
            while ((p = body.find("header.", p)) != std::string::npos) {
                body.replace(p, strlen("header."), "header->");
                p += strlen("header->");
            }
            p = 0;
            while ((p = body.find("return TC_ACT_SHOT;", p)) != std::string::npos) {
                body.replace(p, strlen("return TC_ACT_SHOT;"), "return -1;");
                p += strlen("return -1;");
            }
            std::string helper;
            helper += "__attribute__((noinline)) int " + std::string(helperName.c_str()) +
                      "(struct __sk_buff *skb, struct " + std::string(typeName.c_str()) +
                      " *header, unsigned offset_bits)\n{\n";
            helper += "    if (!header || offset_bits > " +
                      std::to_string(tcOptions.outlineDeparserMax) +
                      " * 8 || (offset_bits & 7)) return -1;\n";
            helper += "    if (!header->ebpf_valid) return offset_bits;\n";
            helper += "    void *pkt = (void *)(long)skb->data + (offset_bits >> 3);\n";
            helper += "    void *ebpf_packetEnd = (void *)(long)skb->data_end;\n";
            helper += "    unsigned ebpf_packetOffsetInBits = 0;\n";
            helper += "    unsigned char ebpf_byte;\n";
            helper += body;
            helper += "    return offset_bits + ebpf_packetOffsetInBits;\n}\n\n";
            helpers.push_back(helper);
        }
        std::string call;
        call += b.indent + "{\n";
        call += b.indent + "    int next = " + std::string(helperName.c_str()) + "(skb, &" +
                hdrName + "->" + std::string(b.field.c_str()) + ", ebpf_packetOffsetInBits);\n";
        call += b.indent + "    if (next < 0 || (unsigned)next > " +
                std::to_string(tcOptions.outlineDeparserMax) + " * 8) return TC_ACT_SHOT;\n";
        call += b.indent + "    ebpf_packetOffsetInBits = (unsigned)next;\n";
        call += b.indent + "}";
        code.replace(b.start, b.close - b.start + 1, call);
    }

    for (auto &helper : helpers) builder->append(helper);
    outlinedHeaderCode = code;
}

void IngressDeparserPNA::emit(EBPF::CodeBuilder *builder) {
    codeGen->setBuilder(builder);
    emitExternDefinition(builder);
    for (auto a : controlBlock->container->controlLocals) {
        if (a->is<IR::Declaration_Variable>()) {
            auto vd = a->to<IR::Declaration_Variable>();
            if (vd->type->toString() == headers->type->toString() ||
                vd->type->toString() == user_metadata->type->toString()) {
                codeGen->isPointerVariable(a->name.name);
                codeGen->useAsPointerVariable(vd->name);
            }
        }
        emitDeclaration(builder, a);
    }

    emitDeparserExternCalls(builder);
    builder->newline();

    emitPreDeparser(builder);

    builder->emitIndent();
    builder->appendFormat("int %s = 0", this->outerHdrLengthVar.c_str());
    builder->endOfStatement(true);

    auto incrementer = new SizeScanner(this);
    incrementer->setBuilder(builder);
    incrementer->copyPointerVariables(codeGen);
    incrementer->substitute(this->headers, this->parserHeaders);
    controlBlock->container->body->apply(*incrementer);

    builder->newline();
    builder->emitIndent();
    builder->appendFormat("__u16 saved_proto = 0");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("bool have_saved_proto = false");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendLine("// bpf_skb_adjust_room works only when protocol is IPv4 or IPv6");
    builder->emitIndent();
    builder->appendLine("// 0x0800 = IPv4, 0x86dd = IPv6");
    builder->emitIndent();
    builder->append(
        "if ((skb->protocol != bpf_htons(0x0800)) && (skb->protocol != bpf_htons(0x86dd))) ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("saved_proto = skb->protocol");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("have_saved_proto = true");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("bpf_p4tc_skb_set_protocol(skb, &sa->set, bpf_htons(0x0800))");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("bpf_p4tc_skb_meta_set(skb, &sa->set, sizeof(sa->set))");
    builder->endOfStatement(true);
    builder->blockEnd(true);
    builder->emitIndent();
    builder->endOfStatement(true);

    emitBufferAdjusts(builder);

    builder->newline();
    builder->emitIndent();
    builder->append("if (have_saved_proto) ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("bpf_p4tc_skb_set_protocol(skb, &sa->set, saved_proto)");
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("bpf_p4tc_skb_meta_set(skb, &sa->set, sizeof(sa->set))");
    builder->endOfStatement(true);
    builder->blockEnd(true);
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("%v = %v;", program->packetStartVar,
                          builder->target->dataOffset(program->model.CPacketName.toString()));
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%v = %v;", program->packetEndVar,
                          builder->target->dataEnd(program->model.CPacketName.toString()));
    builder->newline();

    builder->emitIndent();
    builder->appendFormat("%s = 0", program->offsetVar.c_str());
    builder->endOfStatement(true);

    // emit headers
    if (headersOutlined) {
        builder->append(outlinedHeaderCode);
    } else {
        auto hdrEmitTranslator = new DeparserHdrEmitTranslatorPNA(this);
        hdrEmitTranslator->setBuilder(builder);
        hdrEmitTranslator->copyPointerVariables(codeGen);
        hdrEmitTranslator->substitute(this->headers, this->parserHeaders);
        controlBlock->container->body->apply(*hdrEmitTranslator);
    }

    builder->newline();
}

SizeScanner::SizeScanner(const EBPF::EBPFDeparser *deparser)
    : EBPF::CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      EBPF::DeparserPrepareBufferTranslator(deparser),
      PnaCodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      deparser(deparser) {
    setName("SizeScanner");
}

bool SizeScanner::preorder(const IR::BlockStatement *s) {
    for (auto a : s->components) {
        if (a->is<IR::MethodCallStatement>()) {
            visit(a);
        }
    }
    return false;
}

bool SizeScanner::preorder(const IR::MethodCallStatement *s) {
    visit(s->methodCall);
    return false;
}

void SizeScanner::processMethod(const P4::ExternMethod *m) {
    if (m->method->name.name == p4lib.packetOut.emit.name) {
        if (m->object == deparser->packet_out) {
            auto exp = m->expr->arguments->at(0)->expression;
            auto etype = deparser->program->typeMap->getType(exp);
            auto toemit = etype->to<IR::Type_Header>();
            if (toemit == nullptr) {  // Let DeparserHdrEmitTranslatorPNA::processMethod
                //  generate the error for this case.
                return;
            }
            builder->emitIndent();
            builder->append("if (");
            this->visit(exp);
            builder->appendFormat(".ebpf_valid) %s += ", deparser->outerHdrLengthVar.c_str());
            if (toemit->variable()) {
                visit(exp);
                builder->append(".o.curwidth");
            } else {
                builder->appendFormat("%u", (unsigned int)toemit->width_bits());
            }
            builder->append(";\n");
        } else {
            BUG("emit() should be invoked for only packet_out");
        }
    }
}

void IngressDeparserPNA::emitDeclaration(EBPF::CodeBuilder *builder, const IR::Declaration *decl) {
    if (auto di = decl->to<IR::Declaration_Instance>()) {
        if (emitChecksumDeclaration(builder, program, checksums, di)) return;
    }

    EBPFDeparser::emitDeclaration(builder, decl);
}

static void gen_skb_call(EBPF::CodeBuilder *b, const P4::ExternMethod *m,
                         EBPF::CodeGenInspector *xlat) {
    b->appendFormat("/* SKB metadata: call %s */", m->method->name.name.c_str());
    if (m->method->name.name == "get") {
        if (!m->expr->arguments->empty()) {
            ::P4::error("%1%: takes no arguments", m->method->name.name);
        }
        b->appendFormat("bpf_p4tc_skb_meta_get(skb,&sa->get,sizeof(sa->get))");
    } else if (m->method->name.name == "set") {
        if (!m->expr->arguments->empty()) {
            ::P4::error("%1%: takes no arguments", m->method->name.name);
        }
        b->appendFormat("bpf_p4tc_skb_meta_set(skb,&sa->set,sizeof(sa->set))");
    }
#define GETSET(n)                                                                  \
    else if (m->method->name.name == ("get_" #n)) {                                \
        if (!m->expr->arguments->empty()) {                                        \
            P4::error("%1%: takes no arguments", m->method->name.name);            \
        }                                                                          \
        b->append("bpf_p4tc_skb_get_" #n "(skb,&sa->get)");                        \
    }                                                                              \
    else if (m->method->name.name == ("set_" #n)) {                                \
        if (m->expr->arguments->size() != 1) {                                     \
            P4::error("%1%: requires exactly one argument", m->method->name.name); \
        }                                                                          \
        b->append("bpf_p4tc_skb_set_" #n "(skb,&sa->set,");                        \
        xlat->visit(m->expr->arguments->at(0)->expression);                        \
        b->append(")");                                                            \
    }
    GETSET(tstamp)
    GETSET(mark)
    GETSET(tc_classid)
    GETSET(tc_index)
    GETSET(queue_mapping)
    GETSET(protocol)
    GETSET(tc_at_ingress)
    GETSET(from_ingress)
#undef GETSET
    else {
        P4::error("Unsupported SKB metadata method call %1%", m->method->name.name);
    }
}

static bool is_skb_meta_func(const P4::cstring fname) {
    return (fname == "skb_get_meta") || (fname == "skb_set_tstamp") || (fname == "skb_set_mark") ||
           (fname == "skb_set_queue_mapping") || (fname == "skb_set_protocol") ||
           (fname == "skb_set_tc_classid") || (fname == "skb_set_tc_index") ||
           (fname == "skb_set_meta");
}

static bool is_skb_vlan_func(const P4::cstring fname) {
    return (fname == "skb_get_vlan_present") || (fname == "skb_get_vlan_tci") ||
           (fname == "skb_get_vlan_proto") || (fname == "skb_vlan_push") ||
           (fname == "skb_vlan_pop");
}

void DeparserBodyTranslatorPNA::processFunction(const P4::ExternFunction *function) {
    auto fname = function->expr->method->toString();

    if (is_skb_meta_func(fname) || is_skb_vlan_func(fname)) {
        ::P4::error(ErrorType::ERR_UNEXPECTED,
                    "Unexpected call to extern function %s in the deparser", fname);
    }
}

bool DeparserBodyTranslatorPNA::preorder(const IR::AssignmentStatement *a) {
    auto ltype = typeMap->getType(a->left);

    builder->emitIndent();
    emitTCAssignmentEndianessConversion(ltype, a->left, a->right, nullptr);
    builder->endOfStatement();
    return false;
}

// =====================ConvertToEbpfPNA=============================
const PNAEbpfGenerator *ConvertToEbpfPNA::build(const IR::ToplevelBlock *tlb) {
    /*
     * TYPES
     */
    std::vector<EBPF::EBPFType *> ebpfTypes;
    for (auto d : tlb->getProgram()->objects) {
        if (d->is<IR::Type>() && !d->is<IR::IContainer>() && !d->is<IR::Type_Extern>() &&
            !d->is<IR::Type_Parser>() && !d->is<IR::Type_Control>() && !d->is<IR::Type_Typedef>() &&
            !d->is<IR::Type_Error>()) {
            if (d->srcInfo.isValid()) {
                auto sourceFile = d->srcInfo.getSourceFile();
                if (sourceFile.endsWith("/pna.p4")) {
                    // do not generate standard PNA types
                    continue;
                }
            }

            auto type = EBPF::EBPFTypeFactory::instance->create(d->to<IR::Type>());
            if (type == nullptr) continue;
            ebpfTypes.push_back(type);
        }
    }

    /*
     * PIPELINE
     */
    auto pipeline = tlb->getMain()->checkedTo<IR::PackageBlock>();
    auto pipelineParser = pipeline->getParameterValue("main_parser"_cs);
    BUG_CHECK(pipelineParser != nullptr, "No parser block found");
    auto pipelineControl = pipeline->getParameterValue("main_control"_cs);
    BUG_CHECK(pipelineControl != nullptr, "No control block found");
    auto pipelineDeparser = pipeline->getParameterValue("main_deparser"_cs);
    BUG_CHECK(pipelineDeparser != nullptr, "No deparser block found");

    auto xdp = new EBPF::XDPHelpProgram(options);

    auto pipeline_converter = new ConvertToEbpfPipelineTC(
        "tc-ingress"_cs, EBPF::TC_INGRESS, options, tcOptions,
        pipelineParser->checkedTo<IR::ParserBlock>(),
        pipelineControl->checkedTo<IR::ControlBlock>(),
        pipelineDeparser->checkedTo<IR::ControlBlock>(), refmap, typemap, tcIR, ebpfTypes);
    pipeline->apply(*pipeline_converter);
    tlb->getProgram()->apply(*pipeline_converter);
    auto tcIngress = pipeline_converter->getEbpfPipeline();

    return new PNAArchTC(options, ebpfTypes, xdp, tcIngress, tcIR);
}

const IR::Node *ConvertToEbpfPNA::preorder(IR::ToplevelBlock *tlb) {
    ebpf_program = build(tlb);
    ebpf_program->pipeline->program = tlb->getProgram();
    return tlb;
}

// =====================ConvertToEbpfPipelineTC=============================
bool ConvertToEbpfPipelineTC::preorder(const IR::PackageBlock *block) {
    (void)block;

    pipeline = new TCIngressPipelinePNA(name, options, tcOptions, refmap, typemap);
    pipeline->sectionName = "p4tc/main"_cs;
    auto parser_converter = new ConvertToEBPFParserPNA(pipeline, typemap);
    parserBlock->apply(*parser_converter);
    pipeline->parser = parser_converter->getEBPFParser();
    CHECK_NULL(pipeline->parser);

    auto control_converter =
        new ConvertToEBPFControlPNA(pipeline, pipeline->parser->headers, refmap, type, tcIR);
    controlBlock->apply(*control_converter);
    pipeline->control = control_converter->getEBPFControl();
    CHECK_NULL(pipeline->control);

    auto deparser_converter = new ConvertToEBPFDeparserPNA(
        pipeline, pipeline->parser->headers, pipeline->control->outputStandardMetadata, tcIR,
        ebpfTypes, tcOptions);
    deparserBlock->apply(*deparser_converter);
    pipeline->deparser = deparser_converter->getEBPFDeparser();
    CHECK_NULL(pipeline->deparser);

    return true;
}

// =====================ConvertToEBPFParserPNA=============================
bool ConvertToEBPFParserPNA::preorder(const IR::ParserBlock *prsr) {
    auto pl = prsr->container->type->applyParams;
    parser = new TC::EBPFPnaParser(program, prsr, typemap);
    unsigned numOfParams = 4;

    if (pl->size() != numOfParams) {
        ::P4::error(ErrorType::ERR_EXPECTED, "Expected parser to have exactly %1% parameters",
                    numOfParams);
        return false;
    }

    auto it = pl->parameters.begin();
    parser->packet = *it;
    ++it;
    parser->headers = *it;
    ++it;
    parser->user_metadata = *it;
    ++it;
    parser->inputMetadata = *it;
    ++it;

    for (auto state : prsr->container->states) {
        auto ps = new EBPF::EBPFParserState(state, parser);
        parser->states.push_back(ps);
    }

    auto ht = typemap->getType(parser->headers);
    if (ht == nullptr) return false;
    parser->headerType = EBPF::EBPFTypeFactory::instance->create(ht);

    parser->visitor->useAsPointerVariable(parser->user_metadata->name.name);
    parser->visitor->useAsPointerVariable(parser->headers->name.name);

    return true;
}

bool ConvertToEBPFParserPNA::preorder(const IR::P4ValueSet *pvs) {
    cstring extName = EBPF::EBPFObject::externalName(pvs);
    auto instance = new EBPF::EBPFValueSet(program, pvs, extName, parser->visitor);
    parser->valueSets.emplace(pvs->name.name, instance);

    return false;
}

void EBPFControlPNA::emit(EBPF::CodeBuilder *builder) {
    for (auto h : pna_hashes) h.second->emitVariables(builder);
    EBPF::EBPFControl::emit(builder);
}

// =====================ConvertToEBPFControlPNA=============================
bool ConvertToEBPFControlPNA::preorder(const IR::ControlBlock *ctrl) {
    control = new EBPFControlPNA(program, ctrl, parserHeaders);
    program->control = control;
    program->as<EBPF::EBPFPipeline>().control = control;
    control->hitVariable = refmap->newName("hit");
    auto pl = ctrl->container->type->applyParams;
    unsigned numOfParams = 4;
    if (pl->size() != numOfParams) {
        ::P4::error(ErrorType::ERR_EXPECTED, "Expected control to have exactly %1% parameters",
                    numOfParams);
        return false;
    }
    auto it = pl->parameters.begin();
    control->headers = *it;
    ++it;
    control->user_metadata = *it;
    ++it;
    control->inputStandardMetadata = *it;
    ++it;
    control->outputStandardMetadata = *it;

    control->touched_skb_metadata = false;

    auto codegen = new ControlBodyTranslatorPNA(control, tcIR);
    codegen->substitute(control->headers, parserHeaders);

    if (type != EBPF::TC_EGRESS && type != EBPF::XDP_EGRESS) {
        codegen->useAsPointerVariable(control->outputStandardMetadata->name.name);
    }

    codegen->useAsPointerVariable(control->headers->name.name);
    codegen->useAsPointerVariable(control->user_metadata->name.name);

    control->codeGen = codegen;

    for (auto a : ctrl->constantValue) {
        auto b = a.second;
        if (auto *block = b->to<IR::Block>()) {
            this->visit(block);
        }
    }
    return true;
}

bool ConvertToEBPFControlPNA::preorder(const IR::TableBlock *tblblk) {
    EBPFTablePNA *table = new EBPFTablePNA(program, tblblk, control->codeGen, tcIR);
    control->tables.emplace(tblblk->container->name, table);
    return true;
}

bool ConvertToEBPFControlPNA::checkPnaTimestampMem(const IR::Member *m) {
    if (m->expr != nullptr && m->expr->type != nullptr) {
        if (auto str_type = m->expr->type->to<IR::Type_Struct>()) {
            if (str_type->name == "pna_main_input_metadata_t" && m->member.name == "timestamp") {
                return true;
            }
        }
    }
    return false;
}

bool ConvertToEBPFControlPNA::preorder(const IR::Member *m) {
    // the condition covers timestamp field in pna_main_input_metadata_t
    if (checkPnaTimestampMem(m)) {
        control->timestampIsUsed = true;
    }
    return true;
}

bool ConvertToEBPFControlPNA::preorder(const IR::IfStatement *ifState) {
    if (ifState->condition->is<IR::Equ>()) {
        auto i = ifState->condition->to<IR::Equ>();
        if (auto rightMem = i->right->to<IR::Member>()) {
            if (checkPnaTimestampMem(rightMem)) control->timestampIsUsed = true;
        }
        if (auto leftMem = i->left->to<IR::Member>()) {
            if (checkPnaTimestampMem(leftMem)) control->timestampIsUsed = true;
        }
    }
    return true;
}

bool ConvertToEBPFControlPNA::preorder(const IR::Declaration_Variable *decl) {
    if (type == EBPF::TC_INGRESS || type == EBPF::XDP_INGRESS) {
        if (decl->type->is<IR::Type_Name>() &&
            decl->type->to<IR::Type_Name>()->path->name.name == "pna_main_output_metadata_t") {
            control->codeGen->useAsPointerVariable(decl->name.name);
        }
    }
    return true;
}

bool ConvertToEBPFControlPNA::preorder(const IR::ExternBlock *instance) {
    auto di = instance->node->to<IR::Declaration_Instance>();
    if (di == nullptr) return false;
    cstring name = EBPF::EBPFObject::externalName(di);
    cstring typeName = instance->type->getName().name;
    if (typeName == "Hash") {
        auto hash = new EBPFHashPNA(program, di, name);
        control->pna_hashes.emplace(name, hash);
    } else if (typeName == "Register") {
        auto reg = new EBPFRegisterPNA(program, name, di, control->codeGen);
        control->pna_registers.emplace(name, reg);
        control->addExternDeclaration = true;
    } else if (typeName == "DirectCounter") {
        control->addExternDeclaration = true;
        return false;
    } else if (typeName == "Counter") {
        control->addExternDeclaration = true;
        auto ctr = new EBPFCounterPNA(program, di, name, control->codeGen);
        control->counters.emplace(name, ctr);
    } else if (typeName == "DirectMeter") {
        control->addExternDeclaration = true;
    } else if (typeName == "Meter") {
        control->addExternDeclaration = true;
        auto met = new EBPFMeterPNA(program, name, di, control->codeGen);
        control->meters.emplace(name, met);
    } else if (typeName == "Random") {
        auto rand = new EBPFRandomPNA(di);
        control->pna_randoms.emplace(name, rand);
    } else {
        ::P4::error(ErrorType::ERR_UNEXPECTED, "Unexpected block %s nested within control",
                    instance);
    }

    return false;
}

// =====================ConvertToEBPFDeparserPNA=============================
bool ConvertToEBPFDeparserPNA::preorder(const IR::ControlBlock *ctrl) {
    deparser = new IngressDeparserPNA(program, ctrl, parserHeaders, istd, tcOptions);
    if (!deparser->build()) {
        BUG("failed to build deparser");
    }

    deparser->codeGen->substitute(deparser->headers, parserHeaders);
    deparser->codeGen->useAsPointerVariable(deparser->headers->name.name);

    deparser->codeGen->useAsPointerVariable(deparser->user_metadata->name.name);

    this->visit(ctrl->container);

    return false;
}

bool ConvertToEBPFDeparserPNA::preorder(const IR::Declaration_Instance *di) {
    if (auto typeSpec = di->type->to<IR::Type_Specialized>()) {
        auto baseType = typeSpec->baseType;
        auto typeName = baseType->to<IR::Type_Name>()->path->name.name;
        if (typeName == "Digest") {
            deparser->addExternDeclaration = true;
            cstring instance = EBPF::EBPFObject::externalName(di);
            auto digest = new EBPFDigestPNA(program, di, typeName, tcIR);

            if (digest->valueType->is<EBPF::EBPFStructType>()) {
                for (auto type : ebpfTypes) {
                    if (type->is<EBPF::EBPFStructType>()) {
                        auto structType = type->to<EBPF::EBPFStructType>();
                        auto digestType = digest->valueType->to<EBPF::EBPFStructType>();

                        if (digestType->name == structType->name) structType->packed = true;
                    }
                }
            }
            deparser->digests.emplace(instance, digest);
        }
    }

    return false;
}

// =====================ControlBodyTranslatorPNA=============================
ControlBodyTranslatorPNA::ControlBodyTranslatorPNA(const EBPFControlPNA *control)
    : EBPF::CodeGenInspector(control->program->refMap, control->program->typeMap),
      EBPF::ControlBodyTranslator(control),
      PnaCodeGenInspector(control->program->refMap, control->program->typeMap) {}

ControlBodyTranslatorPNA::ControlBodyTranslatorPNA(const EBPFControlPNA *control,
                                                   const ConvertToBackendIR *tcIR)
    : EBPF::CodeGenInspector(control->program->refMap, control->program->typeMap),
      EBPF::ControlBodyTranslator(control),
      PnaCodeGenInspector(control->program->refMap, control->program->typeMap),
      tcIR(tcIR) {}

bool ControlBodyTranslatorPNA::preorder(const IR::Member *m) {
    if ((m->expr != nullptr) && (m->expr->type != nullptr)) {
        if (auto st = m->expr->type->to<IR::Type_Struct>()) {
            if (st->name == "pna_main_input_metadata_t") {
                if (m->member.name == "input_port") {
                    builder->append("skb->ifindex");
                    return false;
                } else if (m->member.name == "parser_error") {
                    builder->append("hdrMd->parser_error");
                    return false;
                } else {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                                "%1%: this metadata field is not supported", m);
                }
            }
        }
    }
    return CodeGenInspector::preorder(m);
}

ControlBodyTranslatorPNA::ControlBodyTranslatorPNA(const EBPFControlPNA *control,
                                                   const ConvertToBackendIR *tcIR,
                                                   const EBPF::EBPFTablePSA *table)
    : EBPF::CodeGenInspector(control->program->refMap, control->program->typeMap),
      EBPF::ControlBodyTranslator(control),
      PnaCodeGenInspector(control->program->refMap, control->program->typeMap),
      tcIR(tcIR),
      table(table) {}

cstring ControlBodyTranslatorPNA::getParamName(const IR::PathExpression *expr) {
    return expr->path->name.name;
}

bool ControlBodyTranslatorPNA::IsTableAddOnMiss(const IR::P4Table *table) {
    auto property = table->getBooleanProperty("add_on_miss"_cs);
    if (property && property->value) {
        return true;
    }
    return false;
}

const IR::P4Action *ControlBodyTranslatorPNA::FindTableAction(cstring actionName,
                                                              cstring externName, bool addOnMiss) {
    for (auto a : table->actionList->actionList) {
        auto adecl = control->program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->to<IR::P4Action>();
        if (action->name.originalName != actionName) continue;
        if (a->getAnnotation("defaultonly"_cs)) {
            if (addOnMiss)
                ::P4::error(ErrorType::ERR_UNEXPECTED,
                            "%1% hit action %2% cannot be annotated with defaultonly.", externName,
                            actionName);
            else
                ::P4::error(ErrorType::ERR_UNEXPECTED,
                            "%1% action %2% cannot be annotated with defaultonly.", externName,
                            actionName);
            return nullptr;
        }
        return action;
    }
    if (addOnMiss)
        ::P4::error(ErrorType::ERR_UNEXPECTED,
                    "%1% extern can only be applied for one of the hit action of table "
                    "%2%. %3% is not hit action of table.",
                    externName, table->instanceName, actionName);
    else
        ::P4::error(ErrorType::ERR_UNEXPECTED,
                    "%1% is not an action of table %2%, so no entry of that table can "
                    "carry it.",
                    actionName, table->instanceName);
    return nullptr;
}

const IR::P4Action *ControlBodyTranslatorPNA::GetAddOnMissHitAction(cstring actionName,
                                                                    cstring externName) {
    return FindTableAction(actionName, externName, true);
}

void ControlBodyTranslatorPNA::ValidateAddOnMissMissAction(const IR::P4Action *act,
                                                           cstring externName) {
    if (!act) {
        ::P4::error(ErrorType::ERR_UNEXPECTED, "%1% extern can only be used in an action",
                    externName);
        return;
    }
    if (!table) {
        ::P4::error(ErrorType::ERR_UNEXPECTED,
                    "%1% extern can only be used in an action of a table", externName);
        return;
    }
    const IR::P4Table *t = table->table->container;
    const IR::Expression *defaultAction = t->getDefaultAction();
    CHECK_NULL(defaultAction);
    auto defaultActionName = table->getActionNameExpression(defaultAction);
    CHECK_NULL(defaultActionName);
    if (defaultActionName->path->name.originalName != act->name.originalName) {
        ::P4::error(ErrorType::ERR_UNEXPECTED,
                    "%1% extern can only be applied in default action of the table.", externName);
    }
    if (!IsTableAddOnMiss(t)) {
        ::P4::warning(ErrorType::WARN_MISSING,
                      "%1% extern can only be used in an action"
                      " of a table with property add_on_miss equals to true.",
                      externName);
    }
    ((ConvertToBackendIR *)tcIR)->updateAddOnMissTable(t);
}

void ControlBodyTranslatorPNA::beginExternCondition(const IR::Expression *condition) {
    builder->emitIndent();
    builder->append("if (");
    visit(condition);
    builder->append(") ");
    builder->blockStart();
}

/* The match kinds of the table's key that the kernel refuses an expiry update
 * for, named the way the program declared them.  Every kind but exact reaches
 * the kernel as a non-exact key. */
static cstring nonExactKeyKinds(const IR::P4Table *t, P4::ReferenceMap *refMap) {
    auto key = t->getKey();
    if (key == nullptr) return nullptr;
    std::vector<cstring> kinds;
    for (auto k : key->keyElements) {
        auto mtdecl = refMap->getDeclaration(k->matchType->path, true);
        auto matchType = mtdecl->getNode()->checkedTo<IR::Declaration_ID>();
        cstring name = matchType->name.name;
        if (name == P4::P4CoreLibrary::instance().exactMatch.name) continue;
        if (std::find(kinds.begin(), kinds.end(), name) == kinds.end()) kinds.push_back(name);
    }
    cstring result = nullptr;
    for (auto kind : kinds) result = result == nullptr ? kind : result + " and " + kind;
    return result;
}

void ControlBodyTranslatorPNA::warnNonExactExpireTime(const P4::ExternFunction *call) {
    if (table == nullptr) return;
    auto controlName = control->controlBlock->getName().originalName;
    auto tableName = table->instanceName.substr(controlName.size() + 1);
    /* The table definition's match type is what the kernel is told the table is,
     * and it folds a range, rangelist or optional key into the ternary bucket.
     * The generic isTernaryTable()/isLPMTable() pair knows only the two literal
     * kinds, so it would stay silent for those three. */
    if (((ConvertToBackendIR *)tcIR)->getTableMatchType(tableName) == TC::EXACT_TYPE) return;
    cstring kinds = nonExactKeyKinds(table->table->container, control->program->refMap);
    ::P4::warning(ErrorType::WARN_UNSUPPORTED,
                  "%1%: the target moves the expiry of an entry only in a table whose key "
                  "is exact-match; table %2% is keyed by %3%, so this call does nothing",
                  call->expr->method, tableName, kinds);
}

void ControlBodyTranslatorPNA::emitSetEntryExpireTime(const IR::Expression *expireTimeProfileId) {
    /* Keep the 292-byte update block in per-CPU header metadata. */
    ((ConvertToBackendIR *)tcIR)->uses_set_entry_expire_time = true;
    builder->emitIndent();
    builder->appendLine("/* construct key */");
    builder->emitIndent();
    builder->appendLine(
        "struct p4tc_table_entry_create_bpf_params__local *update_params = "
        "&hdrMd->p4tc_create_params;");
    builder->emitIndent();
    builder->appendLine(
        "__builtin_memset(&update_params->act_bpf, 0, "
        "sizeof(update_params->act_bpf));");
    builder->emitIndent();
    builder->appendLine("update_params->pipeid = p4tc_filter_fields.pipeid;");
    builder->emitIndent();
    builder->appendLine("update_params->handle = p4tc_filter_fields.handle;");
    builder->emitIndent();
    builder->appendLine("update_params->classid = p4tc_filter_fields.classid;");
    builder->emitIndent();
    builder->appendLine("update_params->chain = p4tc_filter_fields.chain;");
    builder->emitIndent();
    builder->appendLine("update_params->proto = p4tc_filter_fields.proto;");
    builder->emitIndent();
    builder->appendLine("update_params->prio = p4tc_filter_fields.prio;");
    builder->emitIndent();
    auto controlName = control->controlBlock->getName().originalName;
    // table->instanceName is "<control>_<table>".
    auto tableName = table->instanceName.substr(controlName.size() + 1);
    auto tblId = tcIR->getTableId(tableName);
    BUG_CHECK(tblId != 0, "Table ID not found");
    builder->appendFormat("update_params->tblid = %d;", tblId);
    builder->newline();
    builder->emitIndent();
    builder->append("update_params->profile_id = ");
    visit(expireTimeProfileId);
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->append(
        "bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), &key, "
        "sizeof(key))");
}

static const IR::Type *resolveTypeName(P4::TypeMap *typeMap, const IR::Type *type) {
    const IR::Type *t = type;
    while (auto tn = t == nullptr ? nullptr : t->to<IR::Type_Name>())
        t = typeMap->getTypeType(tn, true);
    return t;
}

/* Structural key type equality; bit types compare by width and signedness. */
static bool sameType(P4::TypeMap *typeMap, const IR::Type *left, const IR::Type *right) {
    left = resolveTypeName(typeMap, left);
    right = resolveTypeName(typeMap, right);
    if (left == nullptr || right == nullptr) return false;
    if (auto lb = left->to<IR::Type_Bits>()) {
        auto rb = right->to<IR::Type_Bits>();
        return rb != nullptr && lb->width_bits() == rb->width_bits() &&
               lb->isSigned == rb->isSigned;
    }
    return typeMap->equivalent(left, right);
}

/* Unnamed struct literals start out as tuples; EliminateTuples turns them
 * into a generated tuple_N struct whose fields are f0, f1, ... .  Such a
 * literal has no field names to bind by, so its values are positional. */
static bool isGeneratedTupleStruct(const IR::Type_StructLike *st) {
    if (st == nullptr || st->srcInfo.isValid()) return false;
    if (!st->name.originalName.startsWith("tuple_")) return false;
    unsigned index = 0;
    for (auto *field : st->fields) {
        cstring expected = "f"_cs + Util::toString(index++);
        if (field->name.originalName != expected) return false;
    }
    return true;
}

/* A named struct literal may have had its fields or the action's parameters
 * renamed by an earlier pass; their original/external names are what the
 * caller wrote. */
static const IR::NamedExpression *findNamedComponent(const IR::StructExpression *expr,
                                                     const IR::ID &fieldName,
                                                     cstring externalName) {
    if (expr == nullptr) return nullptr;
    for (auto *component : expr->components) {
        cstring name = component->name.name;
        cstring original = component->name.originalName;
        if (name == fieldName.name || original == fieldName.name ||
            name == fieldName.originalName || original == fieldName.originalName ||
            (!externalName.isNullOrEmpty() && (name == externalName || original == externalName)))
            return component;
    }
    return nullptr;
}

/* A value held in a byte array needs getPrimitive/storePrimitive to move
 * through a numeric scalar; a literal or computed scalar expression is
 * already that scalar and must not be cast to a pointer. */
static bool isStoredFieldExpression(const IR::Expression *expr) {
    return expr != nullptr && (expr->is<IR::Member>() || expr->is<IR::PathExpression>());
}

/* A named action-parameter struct must declare its members in the action's
 * parameter order, with the same names and types.  P4 lets an initializer
 * reorder the members, so the literal is mapped by name afterwards. */
static bool validateActionParamsStruct(P4::TypeMap *typeMap, const IR::P4Action *action,
                                       const IR::Type_StructLike *structType, cstring callName,
                                       const IR::Expression *actionParams) {
    auto parameters = action->getParameters();
    if (structType->fields.size() != parameters->parameters.size()) {
        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                    "%1%: the action parameters have %2% member(s) but action %3% has "
                    "%4% parameter(s)",
                    actionParams, structType->fields.size(), action->name,
                    parameters->parameters.size());
        return false;
    }
    for (size_t i = 0; i < parameters->parameters.size(); ++i) {
        auto sf = structType->fields.at(i);
        auto parameter = parameters->parameters.at(i);
        if (sf->name.originalName != parameter->name.originalName ||
            !sameType(typeMap, sf->type, parameter->type)) {
            ::P4::error(ErrorType::ERR_TYPE_ERROR,
                        "the action parameters of %1% must match the parameters of %2% by "
                        "name and type; member %3% does not match parameter %4%",
                        callName, action->name, sf->name, parameter->name);
            return false;
        }
    }
    return true;
}

const IR::P4Action *ControlBodyTranslatorPNA::GetTableAction(cstring actionName,
                                                             cstring externName) {
    return FindTableAction(actionName, externName, false);
}

cstring ControlBodyTranslatorPNA::KeyElementName(const IR::KeyElement *key) {
    if (auto mem = key->expression->to<IR::Member>()) return mem->member.name;
    if (auto path = key->expression->to<IR::PathExpression>()) return path->path->name.name;
    // An unnamed expression matches by position and type only.
    return cstring();
}

/* Copy one field between a caller-side value and an entry or key field.  A field
 * that is not a machine scalar is held as a byte array and moves through
 * getPrimitive/storePrimitive; an encoding change reverses its bytes, which the
 * byte-swap expresses on the loaded value shifted into the significant end. */
void ControlBodyTranslatorPNA::emitEntryFieldCopy(const EBPF::EBPFScalarType *scalar,
                                                  cstring srcOrder, cstring dstOrder,
                                                  bool srcIsStorage,
                                                  const std::function<void()> &emitDst,
                                                  const std::function<void()> &emitSrc) {
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    builder->emitIndent();
    if (scalar == nullptr) {
        emitDst();
        builder->append(" = ");
        emitSrc();
        builder->endOfStatement(true);
        return;
    }
    unsigned width = scalar->widthInBits();
    unsigned impl = scalar->implementationWidthInBits();
    unsigned loadSize = width <= 16 ? 16 : width <= 32 ? 32 : 64;
    cstring toHost = loadSize == 16   ? "bpf_ntohs"_cs
                     : loadSize == 32 ? "bpf_ntohl"_cs
                                      : "ntohll"_cs;
    cstring toNetwork = loadSize == 16   ? "bpf_htons"_cs
                        : loadSize == 32 ? "bpf_htonl"_cs
                                         : "bpf_htonll"_cs;
    cstring swap = nullptr;
    if (width > 8 && srcOrder != dstOrder) swap = dstOrder == "HOST" ? toHost : toNetwork;

    if (impl > 64) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED,
                    "a keyed entry operation cannot copy a %1%-bit field; fields wider "
                    "than 64 bits are not supported",
                    scalar->widthInBits());
        return;
    }
    if (tcTarget->isPrimitiveByteAligned(impl)) {
        emitDst();
        builder->append(" = ");
        if (!swap.isNullOrEmpty()) builder->appendFormat("%v(", swap);
        emitSrc();
        if (!swap.isNullOrEmpty()) builder->append(")");
        builder->endOfStatement(true);
        return;
    }

    unsigned storeSize = impl <= 32 ? 32 : 64;
    cstring storePrimitive = storeSize == 32 ? "storePrimitive32"_cs : "storePrimitive64"_cs;
    cstring getPrimitive = storeSize == 32 ? "getPrimitive32"_cs : "getPrimitive64"_cs;
    unsigned shift = loadSize - width;
    builder->appendFormat("%v((u8 *)&", storePrimitive);
    emitDst();
    builder->appendFormat(", %d, ", impl);
    if (swap.isNullOrEmpty()) {
        if (srcIsStorage) {
            builder->appendFormat("%v((u8 *)", getPrimitive);
            emitSrc();
            builder->appendFormat(", %d)", impl);
        } else {
            emitSrc();
        }
    } else if (dstOrder == "HOST") {
        builder->appendFormat("%v(", swap);
        if (shift != 0) builder->append("(u64)(");
        if (srcIsStorage) {
            builder->appendFormat("%v((u8 *)", getPrimitive);
            emitSrc();
            builder->appendFormat(", %d)", impl);
        } else {
            if (shift == 0) builder->append("(");
            emitSrc();
            if (shift == 0) builder->append(")");
        }
        if (shift != 0) builder->appendFormat(") << %d", shift);
        builder->append(")");
    } else {
        builder->appendFormat("%v(", swap);
        if (srcIsStorage) {
            builder->appendFormat("%v((u8 *)", getPrimitive);
            emitSrc();
            builder->appendFormat(", %d)", impl);
        } else {
            emitSrc();
        }
        builder->append(")");
        if (shift != 0) builder->appendFormat(" >> %d", shift);
    }
    builder->append(")");
    builder->endOfStatement(true);
}

void ControlBodyTranslatorPNA::emitKeyFromStruct(cstring keyname, const IR::Expression *keyExpr,
                                                 unsigned tblId) {
    /* The keyed operations name one entry by its key, which the kernel's
     * lookup and update paths define for an exact-match table only. */
    {
        auto controlName = control->controlBlock->getName().originalName;
        cstring tableName = table->instanceName.substr(controlName.size() + 1);
        if (tcIR->getTableMatchType(tableName) != TC::EXACT_TYPE) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "%1%: the keyed entry operations are defined for exact-match "
                        "tables only; table %2% matches on another kind",
                        keyExpr, table->instanceName);
            return;
        }
    }
    auto keyType = typeMap->getType(keyExpr, true);
    auto structType = keyType == nullptr ? nullptr : keyType->to<IR::Type_StructLike>();
    if (structType == nullptr) {
        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                    "%1%: the key of a keyed entry operation must be a struct whose "
                    "members match the key fields of table %2%",
                    keyExpr, table->instanceName);
        return;
    }
    auto keyElements = table->keyGenerator->keyElements;
    if (structType->fields.size() != keyElements.size()) {
        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                    "%1%: the key has %2% member(s) but the key of table %3% has %4% "
                    "field(s)",
                    keyExpr, structType->fields.size(), table->instanceName, keyElements.size());
        return;
    }

    builder->emitIndent();
    builder->appendFormat("struct %s %s", table->keyTypeName.c_str(), keyname.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("__builtin_memset(&%s, 0, sizeof(%s))", keyname.c_str(), keyname.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("%s.keysz = %u;", keyname.c_str(), tcIR->getTableKeysize(tblId));
    builder->newline();

    unsigned index = 0;
    for (auto c : keyElements) {
        auto sf = structType->fields.at(index);
        auto elemType = typeMap->getType(c->expression, true);
        auto keyName = KeyElementName(c);
        if (!keyName.isNullOrEmpty() && keyName != sf->name.originalName) {
            ::P4::error(ErrorType::ERR_TYPE_ERROR,
                        "the key member %1% must be named %2%, the name of the key "
                        "field of table %3% it stands for",
                        sf->name, keyName, table->instanceName);
        }
        if (elemType == nullptr || !sameType(typeMap, sf->type, elemType)) {
            ::P4::error(ErrorType::ERR_TYPE_ERROR,
                        "the key member %1% has type %2%, but the key field it stands "
                        "for has type %3%",
                        sf->name, sf->type, elemType);
        }

        auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
        cstring isKeyBigEndian = tcTarget->getByteOrderFromAnnotation(c);
        /* Reject a caller member whose encoding differs from the key field's. */
        cstring isDefnBigEndian = tcTarget->getByteOrderFromAnnotation(sf);
        if (sf->getAnnotation("tc_type"_cs) != nullptr && isKeyBigEndian != isDefnBigEndian) {
            ::P4::error(ErrorType::ERR_TYPE_ERROR,
                        "the key member %1% declares an encoding that the key field "
                        "of table %2% does not, so it cannot name the same entry",
                        sf->name, table->instanceName);
        }

        auto ebpfType = ::P4::get(table->keyTypes, c);
        cstring fieldName = ::P4::get(table->keyFieldNames, c);
        if (ebpfType == nullptr || fieldName == nullptr) {
            ++index;
            continue;
        }
        EBPF::EBPFScalarType *scalar =
            ebpfType->is<EBPF::EBPFScalarType>() ? ebpfType->to<EBPF::EBPFScalarType>() : nullptr;
        auto structExpr = keyExpr->to<IR::StructExpression>();
        const IR::Expression *keyComponentExpr = nullptr;
        if (structExpr != nullptr) {
            auto component = findNamedComponent(structExpr, sf->name, sf->externalName());
            if (component == nullptr) {
                ::P4::error(ErrorType::ERR_TYPE_ERROR,
                            "the key literal does not name the key member %1% of table %2%",
                            sf->name, table->instanceName);
                return;
            }
            keyComponentExpr = component->expression;
        }
        bool srcIsStorage = structExpr == nullptr || isStoredFieldExpression(keyComponentExpr);
        /* A named struct literal carries the value in the field the name
         * selects, not at the field's type-order position.  For such a value
         * the source byte order is the encoding of the expression actually
         * written; a struct variable's member carries the encoding its
         * declaration gave that member. */
        cstring srcOrder = isDefnBigEndian;
        if (structExpr != nullptr) {
            srcOrder =
                tcTarget->getByteOrder(typeMap, findContext<IR::P4Action>(), keyComponentExpr);
        }
        emitEntryFieldCopy(
            scalar, srcOrder, isKeyBigEndian, srcIsStorage,
            [&]() { builder->appendFormat("%v.%v", keyname, fieldName); },
            [&]() {
                if (structExpr != nullptr) {
                    visit(keyComponentExpr);
                } else {
                    table->codeGen->visit(keyExpr);
                    builder->appendFormat(".%v", sf->externalName());
                }
            });
        ++index;
    }
}

void ControlBodyTranslatorPNA::emitReadEntryByKey(const IR::P4Action *action,
                                                  const IR::Expression *keyExpr,
                                                  const IR::Expression *actionParams) {
    /* A mirrors action_name's parameters in order. */
    auto paramsType = typeMap->getType(actionParams, true);
    auto structType = paramsType == nullptr ? nullptr : paramsType->to<IR::Type_StructLike>();
    auto parameters = action->getParameters();
    if (structType == nullptr) {
        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                    "%1%: the action parameters of read_entry_by_key() must be a struct",
                    actionParams);
        return;
    }
    if (!validateActionParamsStruct(typeMap, action, structType, "read_entry_by_key()"_cs,
                                    actionParams))
        return;

    auto controlName = control->controlBlock->getName().originalName;
    auto tableName = table->instanceName.substr(controlName.size() + 1);
    auto tblId = tcIR->getTableId(tableName);
    BUG_CHECK(tblId != 0, "Table ID not found");
    auto actionIdName = dynamic_cast<const EBPFTablePNA *>(table)->p4ActionToActionIDName(action);
    cstring actionStructName = EBPF::EBPFObject::externalName(action);

    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine("struct p4tc_table_entry_act_bpf_params__local p4tc_keyed_read_params = {");
    builder->increaseIndent();
    builder->emitIndent();
    builder->appendLine(".pipeid = p4tc_filter_fields.pipeid,");
    builder->emitIndent();
    builder->appendFormat(".tblid = %d", tblId);
    builder->newline();
    builder->decreaseIndent();
    builder->emitIndent();
    builder->appendLine("};");
    emitKeyFromStruct("p4tc_keyed_read_key"_cs, keyExpr, tblId);
    builder->emitIndent();
    builder->appendFormat(
        "struct %s *p4tc_keyed_read_value = (struct %s *)"
        "bpf_p4tc_tbl_read_no_touch(skb, &p4tc_keyed_read_params, "
        "sizeof(p4tc_keyed_read_params), &p4tc_keyed_read_key, "
        "sizeof(p4tc_keyed_read_key))",
        table->valueTypeName.c_str(), table->valueTypeName.c_str());
    builder->endOfStatement(true);
    if (keyedEntryResult != nullptr) {
        builder->emitIndent();
        visit(keyedEntryResult);
        builder->append(" = P4TC_READ_ENTRY_NOT_FOUND");
        builder->endOfStatement(true);
    }
    builder->emitIndent();
    builder->append("if (p4tc_keyed_read_value != NULL) ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("if (p4tc_keyed_read_value->action == %v) ", actionIdName);
    builder->blockStart();
    if (keyedEntryResult != nullptr) {
        builder->emitIndent();
        visit(keyedEntryResult);
        builder->append(" = P4TC_READ_ENTRY_SUCCESS");
        builder->endOfStatement(true);
    }
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    for (size_t i = 0; i < parameters->parameters.size(); ++i) {
        auto sf = structType->fields.at(i);
        auto parameter = parameters->parameters.at(i);
        /* Reject a caller member whose encoding differs from the parameter's. */
        cstring paramOrder = tcTarget->getByteOrderFromAnnotation(parameter);
        cstring callerOrder = tcTarget->getByteOrderFromAnnotation(sf);
        if (sf->getAnnotation("tc_type"_cs) != nullptr && callerOrder != paramOrder) {
            ::P4::error(ErrorType::ERR_TYPE_ERROR,
                        "the action parameters of read_entry_by_key() must hold the encoding "
                        "that parameter %1% declares; member %2% does not",
                        parameter->name, sf->name);
            return;
        }
        auto ptype = typeMap->getType(parameter, true);
        auto et = ptype == nullptr ? nullptr : EBPF::EBPFTypeFactory::instance->create(ptype);
        auto scalar = et != nullptr && et->is<EBPF::EBPFScalarType>()
                          ? et->to<EBPF::EBPFScalarType>()
                          : nullptr;
        emitEntryFieldCopy(
            scalar, paramOrder, callerOrder, true,
            [&]() {
                visit(actionParams);
                builder->appendFormat(".%v", sf->externalName());
            },
            [&]() {
                builder->appendFormat("p4tc_keyed_read_value->u.%v.%v", actionStructName,
                                      parameter->externalName());
            });
    }
    builder->blockEnd(true);
    if (keyedEntryResult != nullptr) {
        builder->emitIndent();
        builder->append("else ");
        builder->blockStart();
        builder->emitIndent();
        visit(keyedEntryResult);
        builder->append(" = P4TC_READ_ENTRY_ACTION_MISMATCH");
        builder->endOfStatement(true);
        builder->blockEnd(true);
    }
    builder->blockEnd(true);
    builder->blockEnd(true);
}

void ControlBodyTranslatorPNA::emitSetEntryExpireTimeByKey(
    const IR::Expression *keyExpr, const IR::Expression *expireTimeProfileId) {
    /* Keep the 292-byte update block in per-CPU header metadata. */
    ((ConvertToBackendIR *)tcIR)->uses_set_entry_expire_time = true;
    auto controlName = control->controlBlock->getName().originalName;
    auto tableName = table->instanceName.substr(controlName.size() + 1);
    auto tblId = tcIR->getTableId(tableName);
    BUG_CHECK(tblId != 0, "Table ID not found");

    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine(
        "struct p4tc_table_entry_create_bpf_params__local *update_params = "
        "&hdrMd->p4tc_create_params;");
    builder->emitIndent();
    builder->appendLine(
        "__builtin_memset(&update_params->act_bpf, 0, "
        "sizeof(update_params->act_bpf));");
    builder->emitIndent();
    builder->appendLine("update_params->pipeid = p4tc_filter_fields.pipeid;");
    builder->emitIndent();
    builder->appendLine("update_params->handle = p4tc_filter_fields.handle;");
    builder->emitIndent();
    builder->appendLine("update_params->classid = p4tc_filter_fields.classid;");
    builder->emitIndent();
    builder->appendLine("update_params->chain = p4tc_filter_fields.chain;");
    builder->emitIndent();
    builder->appendLine("update_params->proto = p4tc_filter_fields.proto;");
    builder->emitIndent();
    builder->appendLine("update_params->prio = p4tc_filter_fields.prio;");
    builder->emitIndent();
    builder->appendFormat("update_params->tblid = %d;", tblId);
    builder->newline();
    builder->emitIndent();
    builder->append("update_params->profile_id = ");
    visit(expireTimeProfileId);
    builder->endOfStatement(true);
    emitKeyFromStruct("p4tc_keyed_update_key"_cs, keyExpr, tblId);

    if (keyedEntryResult == nullptr) {
        builder->emitIndent();
        builder->append(
            "(void)bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), "
            "&p4tc_keyed_update_key, sizeof(p4tc_keyed_update_key))");
        builder->endOfStatement(true);
    } else {
        /* Map the kfunc status into the P4 status type. */
        builder->emitIndent();
        builder->appendLine(
            "int p4tc_keyed_status = bpf_p4tc_entry_update(skb, update_params, "
            "sizeof(*update_params), &p4tc_keyed_update_key, "
            "sizeof(p4tc_keyed_update_key));");
        builder->emitIndent();
        visit(keyedEntryResult);
        builder->appendLine(" = p4tc_keyed_status == 0 ? P4TC_SET_ENTRY_EXPIRE_SUCCESS");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -ENOENT ? P4TC_SET_ENTRY_EXPIRE_NOT_FOUND");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -EINVAL ? P4TC_SET_ENTRY_EXPIRE_NOT_DYNAMIC");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -EPERM ? P4TC_SET_ENTRY_EXPIRE_NOT_PERMITTED");
        builder->emitIndent();
        builder->appendLine(": P4TC_SET_ENTRY_EXPIRE_ERROR;");
    }
    builder->blockEnd(true);
}

void ControlBodyTranslatorPNA::emitWriteEntryByKey(const IR::P4Action *action,
                                                   const IR::Expression *keyExpr,
                                                   const IR::Expression *actionParams,
                                                   const IR::Expression *expireTimeProfileId) {
    /* Action id 0 is NoAction in the table's action id space, and the kernel
     * treats a zero action id as an expiry-only update. */
    if (action->name.originalName == "NoAction") {
        ::P4::error(ErrorType::ERR_UNSUPPORTED,
                    "write_entry_by_key() cannot write the NoAction action: the kernel "
                    "uses action id 0 for an expiry-only update");
        return;
    }
    /* A mirrors action_name's parameters in order, as for the read. */
    auto paramsType = typeMap->getType(actionParams, true);
    auto structType = paramsType == nullptr ? nullptr : paramsType->to<IR::Type_StructLike>();
    auto parameters = action->getParameters();
    if (structType == nullptr) {
        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                    "%1%: the action parameters of write_entry_by_key() must be a struct",
                    actionParams);
        return;
    }
    if (!validateActionParamsStruct(typeMap, action, structType, "write_entry_by_key()"_cs,
                                    actionParams))
        return;

    auto controlName = control->controlBlock->getName().originalName;
    auto tableName = table->instanceName.substr(controlName.size() + 1);
    auto tblId = tcIR->getTableId(tableName);
    BUG_CHECK(tblId != 0, "Table ID not found");
    auto actionIdName = dynamic_cast<const EBPFTablePNA *>(table)->p4ActionToActionIDName(action);
    cstring actionStructName = EBPF::EBPFObject::externalName(action);
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    auto structExpr = actionParams->to<IR::StructExpression>();

    ((ConvertToBackendIR *)tcIR)->uses_set_entry_expire_time = true;

    /* Keep the 292-byte update block in per-CPU header metadata. */
    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendLine(
        "struct p4tc_table_entry_create_bpf_params__local *update_params = "
        "&hdrMd->p4tc_create_params;");
    builder->emitIndent();
    builder->appendLine(
        "__builtin_memset(&update_params->act_bpf, 0, "
        "sizeof(update_params->act_bpf));");
    builder->emitIndent();
    builder->appendLine("update_params->pipeid = p4tc_filter_fields.pipeid;");
    builder->emitIndent();
    builder->appendLine("update_params->handle = p4tc_filter_fields.handle;");
    builder->emitIndent();
    builder->appendLine("update_params->classid = p4tc_filter_fields.classid;");
    builder->emitIndent();
    builder->appendLine("update_params->chain = p4tc_filter_fields.chain;");
    builder->emitIndent();
    builder->appendLine("update_params->proto = p4tc_filter_fields.proto;");
    builder->emitIndent();
    builder->appendLine("update_params->prio = p4tc_filter_fields.prio;");
    builder->emitIndent();
    builder->appendFormat("update_params->tblid = %d;", tblId);
    builder->newline();
    builder->emitIndent();
    builder->append("update_params->profile_id = ");
    visit(expireTimeProfileId);
    builder->endOfStatement(true);
    emitKeyFromStruct("p4tc_keyed_write_key"_cs, keyExpr, tblId);

    if (!parameters->parameters.empty()) {
        builder->emitIndent();
        builder->appendFormat(
            "struct %s *update_act_bpf_val = (struct %s*) "
            "&update_params->act_bpf;",
            table->valueTypeName.c_str(), table->valueTypeName.c_str());
        builder->newline();
        for (size_t i = 0; i < parameters->parameters.size(); ++i) {
            auto sf = structType->fields.at(i);
            auto parameter = parameters->parameters.at(i);
            /* Reject a caller member whose encoding differs from the parameter's. */
            cstring paramOrder = tcTarget->getByteOrderFromAnnotation(parameter);
            cstring declaredOrder = tcTarget->getByteOrderFromAnnotation(sf);
            if (sf->getAnnotation("tc_type"_cs) != nullptr && declaredOrder != paramOrder) {
                ::P4::error(ErrorType::ERR_TYPE_ERROR,
                            "the action parameters of write_entry_by_key() must hold the "
                            "encoding that parameter %1% declares; member %2% does not",
                            parameter->name, sf->name);
                return;
            }
            const IR::Expression *valueExpr = nullptr;
            if (structExpr != nullptr) {
                auto component = findNamedComponent(structExpr, sf->name, sf->externalName());
                if (component == nullptr) {
                    ::P4::error(ErrorType::ERR_TYPE_ERROR,
                                "the action parameter literal does not name member %1%", sf->name);
                    return;
                }
                valueExpr = component->expression;
            }
            cstring callerOrder = declaredOrder;
            if (structExpr != nullptr) {
                callerOrder =
                    tcTarget->getByteOrder(typeMap, findContext<IR::P4Action>(), valueExpr);
            }
            auto ptype = typeMap->getType(parameter, true);
            auto et = ptype == nullptr ? nullptr : EBPF::EBPFTypeFactory::instance->create(ptype);
            auto scalar = et != nullptr && et->is<EBPF::EBPFScalarType>()
                              ? et->to<EBPF::EBPFScalarType>()
                              : nullptr;
            bool srcIsStorage = structExpr == nullptr || isStoredFieldExpression(valueExpr);
            emitEntryFieldCopy(
                scalar, callerOrder, paramOrder, srcIsStorage,
                [&]() {
                    builder->appendFormat("update_act_bpf_val->u.%v.%v", actionStructName,
                                          parameter->externalName());
                },
                [&]() {
                    if (structExpr != nullptr) {
                        /* The value is the one the field name selects, not
                         * necessarily the one at that field's position. */
                        visit(valueExpr);
                    } else {
                        visit(actionParams);
                        builder->appendFormat(".%v", sf->externalName());
                    }
                });
        }
        builder->emitIndent();
        builder->appendFormat("update_act_bpf_val->action = %v;", actionIdName);
        builder->newline();
    } else {
        builder->emitIndent();
        builder->appendFormat("update_params->act_bpf.act_id = %v;", actionIdName);
        builder->newline();
    }

    if (keyedEntryResult == nullptr) {
        builder->emitIndent();
        builder->append(
            "(void)bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), "
            "&p4tc_keyed_write_key, sizeof(p4tc_keyed_write_key))");
        builder->endOfStatement(true);
    } else {
        /* Map the kfunc status into the P4 status type. */
        builder->emitIndent();
        builder->appendLine(
            "int p4tc_keyed_status = bpf_p4tc_entry_update(skb, update_params, "
            "sizeof(*update_params), &p4tc_keyed_write_key, "
            "sizeof(p4tc_keyed_write_key));");
        builder->emitIndent();
        visit(keyedEntryResult);
        builder->appendLine(" = p4tc_keyed_status == 0 ? P4TC_WRITE_ENTRY_SUCCESS");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -ENOENT ? P4TC_WRITE_ENTRY_NOT_FOUND");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -EPERM ? P4TC_WRITE_ENTRY_NOT_PERMITTED");
        builder->emitIndent();
        builder->appendLine(": p4tc_keyed_status == -ENOSPC ? P4TC_WRITE_ENTRY_NO_INSTANCE");
        builder->emitIndent();
        builder->appendLine(": P4TC_WRITE_ENTRY_ERROR;");
    }
    builder->blockEnd(true);
}

void ControlBodyTranslatorPNA::emitAddEntry(cstring actionName, const IR::Expression *actionParams,
                                            const IR::Expression *expireTimeProfileId,
                                            cstring externName, bool scopeOpened) {
    auto controlName = control->controlBlock->getName().originalName;

    if (auto action = GetAddOnMissHitAction(actionName, externName)) {
        /* Every call gets its own scope so declarations do not collide. */
        if (!scopeOpened) {
            builder->emitIndent();
            builder->blockStart();
        }
        /* Keep the 292-byte create block in per-CPU header metadata and clear the value. */
        builder->emitIndent();
        builder->appendLine("/* construct key */");
        builder->emitIndent();
        builder->appendLine(
            "struct p4tc_table_entry_create_bpf_params__local *update_params = "
            "&hdrMd->p4tc_create_params;");
        builder->emitIndent();
        builder->appendLine(
            "__builtin_memset(&update_params->act_bpf, 0, "
            "sizeof(update_params->act_bpf));");
        builder->emitIndent();
        builder->appendLine("update_params->pipeid = p4tc_filter_fields.pipeid;");
        builder->emitIndent();
        builder->appendLine("update_params->handle = p4tc_filter_fields.handle;");
        builder->emitIndent();
        builder->appendLine("update_params->classid = p4tc_filter_fields.classid;");
        builder->emitIndent();
        builder->appendLine("update_params->chain = p4tc_filter_fields.chain;");
        builder->emitIndent();
        builder->appendLine("update_params->proto = p4tc_filter_fields.proto;");
        builder->emitIndent();
        builder->appendLine("update_params->prio = p4tc_filter_fields.prio;");
        builder->emitIndent();
        auto tableName = table->instanceName.substr(controlName.size() + 1);
        auto tblId = tcIR->getTableId(tableName);
        BUG_CHECK(tblId != 0, "Table ID not found");
        builder->appendFormat("update_params->tblid = %d;", tblId);
        builder->newline();
        builder->emitIndent();
        builder->append("update_params->profile_id = ");
        visit(expireTimeProfileId);
        builder->endOfStatement(true);

        if (actionParams->is<IR::StructExpression>()) {
            auto paramList = action->getParameters();
            auto literal = actionParams->to<IR::StructExpression>();
            auto components = literal->components;
            if (paramList->parameters.size() != components.size()) {
                ::P4::error(ErrorType::ERR_UNEXPECTED,
                            "Action params in add_entry should be same as no of action "
                            "parameters. %1%",
                            actionParams);
                return;
            }
            auto paramsType = typeMap->getType(actionParams, true);
            auto paramsStructType =
                paramsType == nullptr ? nullptr : paramsType->to<IR::Type_StructLike>();
            bool positional = isGeneratedTupleStruct(paramsStructType);
            if (positional) {
                /* A positional list lowered to a tuple struct names its fields
                 * f0, f1, ... and keeps the components in that order.  A named
                 * literal whose type only spells the same way must still bind
                 * by name. */
                for (size_t index = 0; index < components.size(); index++) {
                    cstring componentName = components.at(index)->name.name;
                    if (!componentName.isNullOrEmpty() &&
                        componentName != paramsStructType->fields.at(index)->name.name) {
                        positional = false;
                        break;
                    }
                }
            }
            if (!positional && paramsStructType != nullptr &&
                !validateActionParamsStruct(typeMap, action, paramsStructType, externName,
                                            actionParams))
                return;
            std::vector<const IR::Expression *> values(paramList->parameters.size(), nullptr);
            if (positional) {
                for (size_t index = 0; index < components.size(); index++)
                    values[index] = components.at(index)->expression;
            } else {
                std::vector<bool> matched(components.size(), false);
                for (size_t index = 0; index < paramList->parameters.size(); index++) {
                    auto param = paramList->getParameter(index);
                    const IR::NamedExpression *found = nullptr;
                    size_t foundIndex = 0;
                    for (size_t ci = 0; ci < components.size(); ci++) {
                        auto component = components.at(ci);
                        cstring name = component->name.name;
                        cstring original = component->name.originalName;
                        cstring external = param->externalName();
                        if (name == external || original == external ||
                            name == param->name.originalName ||
                            original == param->name.originalName || name == param->name.name ||
                            original == param->name.name) {
                            if (found != nullptr) {
                                ::P4::error(ErrorType::ERR_UNEXPECTED,
                                            "action_params names parameter %1% of action %2% more "
                                            "than once",
                                            param->externalName(), actionName);
                                return;
                            }
                            found = component;
                            foundIndex = ci;
                        }
                    }
                    if (found == nullptr) {
                        ::P4::error(ErrorType::ERR_UNEXPECTED,
                                    "action_params does not name the parameter %1% of "
                                    "action %2%",
                                    param->externalName(), actionName);
                        return;
                    }
                    matched[foundIndex] = true;
                    values[index] = found->expression;
                }
                for (size_t ci = 0; ci < components.size(); ci++) {
                    if (!matched[ci]) {
                        ::P4::error(ErrorType::ERR_UNEXPECTED,
                                    "action_params member %1% is not a parameter of action %2%",
                                    components.at(ci)->name.originalName, actionName);
                        return;
                    }
                }
            }
            if (paramList->parameters.size() != 0) {
                builder->emitIndent();
                builder->appendFormat(
                    "struct %s *update_act_bpf_val = "
                    "(struct %s*) &update_params->act_bpf;",
                    table->valueTypeName.c_str(), table->valueTypeName.c_str());
                builder->newline();
                cstring actionExtName = EBPF::EBPFObject::externalName(action);
                for (size_t index = 0; index < paramList->parameters.size(); index++) {
                    auto param = paramList->getParameter(index);
                    if (param->direction != IR::Direction::None) {
                        ::P4::error(ErrorType::ERR_UNEXPECTED,
                                    "Parameters of action called from add_entry should be "
                                    "directionless. %1%",
                                    actionName);
                    }
                    auto valuetype = typeMap->getType(param, true);
                    auto valueType = typeMap->getType(values[index], true);
                    if (!sameType(typeMap, valuetype, valueType)) {
                        ::P4::error(ErrorType::ERR_TYPE_ERROR,
                                    "action_params value for parameter %1% of action %2% has "
                                    "type %3%, but the parameter has type %4%",
                                    param->externalName(), actionName, valueType, valuetype);
                        return;
                    }
                    builder->emitIndent();
                    cstring value =
                        "update_act_bpf_val->u."_cs + actionExtName + "."_cs + param->toString();
                    emitTCAssignmentEndianessConversion(valuetype, nullptr, values[index], value,
                                                        param);
                    builder->endOfStatement();
                    builder->newline();
                }

                builder->emitIndent();
                builder->appendFormat("update_act_bpf_val->action = %v;",
                                      table->p4ActionToActionIDName(action));
                builder->newline();
            } else {
                builder->emitIndent();
                builder->appendFormat("update_params->act_bpf.act_id = %v;",
                                      table->p4ActionToActionIDName(action));
                builder->newline();
            }

        } else {
            ::P4::error(ErrorType::ERR_UNEXPECTED,
                        "action parameters of add_entry extern must be written as a struct "
                        "literal { ... }; a variable of struct type is not supported. %1%",
                        actionParams);
        }
        builder->emitIndent();
        if (addEntryResult == nullptr) {
            builder->append(
                "bpf_p4tc_entry_create_on_miss(skb, update_params, sizeof(*update_params), "
                "&key, sizeof(key))");
            /* The create is its own statement and needs the terminator. */
            builder->endOfStatement(true);
        } else {
            /* Map the kfunc result to the P4 create status. */
            builder->append(
                "int p4tc_create_status = bpf_p4tc_entry_create_on_miss(skb, update_params, "
                "sizeof(*update_params), &key, sizeof(key))");
            builder->endOfStatement(true);
            builder->emitIndent();
            visit(addEntryResult);
            builder->appendLine(" = p4tc_create_status == 0 ? P4TC_ADD_ENTRY_SUCCESS");
            builder->increaseIndent();
            builder->emitIndent();
            builder->appendLine(": p4tc_create_status == -EEXIST ? P4TC_ADD_ENTRY_EXISTS");
            builder->emitIndent();
            builder->appendLine(": p4tc_create_status == -ENOSPC ? P4TC_ADD_ENTRY_NO_SPACE");
            builder->emitIndent();
            builder->append(": P4TC_ADD_ENTRY_NOT_DONE");
            builder->endOfStatement(true);
            builder->decreaseIndent();
        }
        if (!scopeOpened) {
            builder->blockEnd(true);
            /* The block is the whole statement, so no outer terminator. */
            if (addEntryResult == nullptr) builder->supressStatementSemi();
        }
    }
}

void ControlBodyTranslatorPNA::processFunction(const P4::ExternFunction *function) {
    if (function->expr->method->toString() == "send_to_port" ||
        function->expr->method->toString() == "drop_packet") {
        if (function->expr->method->toString() != "drop_packet") {
            builder->emitIndent();
            builder->appendLine("compiler_meta__->drop = false;");
        }
        builder->emitIndent();
        visit(function->expr->method);
        builder->append("(");
        bool first = true;
        for (auto a : *function->expr->arguments) {
            if (!first) builder->append(", ");
            first = false;
            visit(a);
        }
        builder->append(")");
        return;
    } else if (function->expr->method->toString() == "set_entry_expire_time") {
        BUG_CHECK(function->expr->arguments->size() == 1,
                  "%1%: expected one expire time profile argument", function);
        warnNonExactExpireTime(function);
        if (table) {
            /* Every call gets its own scope so declarations do not collide, and
             * the block is the whole statement, so no outer terminator. */
            builder->emitIndent();
            builder->blockStart();
            emitSetEntryExpireTime(function->expr->arguments->at(0)->expression);
            builder->endOfStatement(true);
            builder->blockEnd(true);
            builder->supressStatementSemi();
        }
        return;
    } else if (function->expr->method->toString() == "set_entry_expire_time_if") {
        BUG_CHECK(function->expr->arguments->size() == 2,
                  "%1%: expected a condition and an expire time profile", function);
        warnNonExactExpireTime(function);
        if (table) {
            beginExternCondition(function->expr->arguments->at(0)->expression);
            emitSetEntryExpireTime(function->expr->arguments->at(1)->expression);
            builder->endOfStatement(true);
            builder->blockEnd(true);
            builder->supressStatementSemi();
        }
        return;
    } else if (function->expr->method->toString() == "update_expire_info") {
        BUG_CHECK(function->expr->arguments->size() == 3,
                  "%1%: expected two conditions and an expire time profile", function);
        warnNonExactExpireTime(function);
        if (table) {
            /* PNA expansion for update_expire_info(); restart emits no call. */
            beginExternCondition(function->expr->arguments->at(0)->expression);
            beginExternCondition(function->expr->arguments->at(1)->expression);
            emitSetEntryExpireTime(function->expr->arguments->at(2)->expression);
            builder->endOfStatement(true);
            builder->blockEnd(false);
            builder->append(" else ");
            builder->blockStart();
            builder->emitIndent();
            builder->appendLine(
                "/* restart_expire_timer(): a table hit already advances "
                "the entry's last-hit clock on this target. */");
            builder->blockEnd(true);
            builder->blockEnd(true);
            builder->supressStatementSemi();
        }
        return;
    } else if (function->expr->method->toString() == "restart_expire_timer") {
        BUG_CHECK(function->expr->arguments->size() == 0, "%1%: takes no arguments", function);
        /* A table hit already advances the entry's last-hit clock on this target. */
        builder->emitIndent();
        builder->appendLine(
            "/* restart_expire_timer(): a table hit already advances the "
            "entry's last-hit clock on this target. */");
        builder->supressStatementSemi();
        return;
    } else if (function->expr->method->toString() == "read_entry_by_key") {
        /* Keyed read: no hit count, no timer update, no action execution. */
        auto arguments = function->expr->arguments;
        BUG_CHECK(arguments->size() == 3,
                  "%1%: expected a key, an action name and action parameters", function);
        if (!table) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "%1%: must be called from an action of the table whose entry it "
                        "names",
                        function->expr->method->toString());
            return;
        }
        auto actionName = arguments->at(1)->expression->to<IR::StringLiteral>();
        if (actionName == nullptr) {
            ::P4::error(ErrorType::ERR_UNEXPECTED,
                        "read_entry_by_key(): the action name must be a string literal");
            return;
        }
        auto action = GetTableAction(actionName->value, "read_entry_by_key()"_cs);
        if (action == nullptr) return;
        emitReadEntryByKey(action, arguments->at(0)->expression, arguments->at(2)->expression);
        return;
    } else if (function->expr->method->toString() == "set_entry_expire_time_by_key") {
        auto arguments = function->expr->arguments;
        BUG_CHECK(arguments->size() == 2, "%1%: expected a key and an expire time profile",
                  function);
        if (!table) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "%1%: must be called from an action of the table whose entry it "
                        "names",
                        function->expr->method->toString());
            return;
        }
        emitSetEntryExpireTimeByKey(arguments->at(0)->expression, arguments->at(1)->expression);
        return;
    } else if (function->expr->method->toString() == "set_entry_expire_time_if_by_key") {
        auto arguments = function->expr->arguments;
        BUG_CHECK(arguments->size() == 3,
                  "%1%: expected a condition, a key and an expire time profile", function);
        if (!table) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "%1%: must be called from an action of the table whose entry it "
                        "names",
                        function->expr->method->toString());
            return;
        }
        builder->emitIndent();
        builder->blockStart();
        beginExternCondition(arguments->at(0)->expression);
        emitSetEntryExpireTimeByKey(arguments->at(1)->expression, arguments->at(2)->expression);
        builder->blockEnd(true);
        if (keyedEntryResult != nullptr) {
            /* Report a false condition as SKIPPED. */
            builder->emitIndent();
            builder->append("else ");
            builder->blockStart();
            builder->emitIndent();
            visit(keyedEntryResult);
            builder->append(" = P4TC_SET_ENTRY_EXPIRE_SKIPPED");
            builder->endOfStatement(true);
            builder->blockEnd(true);
        }
        builder->blockEnd(true);
        return;
    } else if (function->expr->method->toString() == "write_entry_by_key") {
        /* add_entry() without the miss, for the entry named by key. */
        auto arguments = function->expr->arguments;
        BUG_CHECK(arguments->size() == 4,
                  "%1%: expected a key, an action name, action parameters and an expire "
                  "time profile",
                  function);
        if (!table) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED,
                        "%1%: must be called from an action of the table whose entry it "
                        "names",
                        function->expr->method->toString());
            return;
        }
        auto actionName = arguments->at(1)->expression->to<IR::StringLiteral>();
        if (actionName == nullptr) {
            ::P4::error(ErrorType::ERR_UNEXPECTED,
                        "write_entry_by_key(): the action name must be a string literal");
            return;
        }
        auto action = GetTableAction(actionName->value, "write_entry_by_key()"_cs);
        if (action == nullptr) return;
        emitWriteEntryByKey(action, arguments->at(0)->expression, arguments->at(2)->expression,
                            arguments->at(3)->expression);
        return;
    } else if (function->expr->method->toString() == "add_entry" ||
               function->expr->method->toString() == "add_entry_if") {
        /*
        add_entry() to be called with the following restrictions:
        * Only from within an action
        * Only if the action is a default action of a table with property add_on_miss equal to true.
        * Only with an action name that is one of the hit actions of that same table. This action
        has parameters that are all directionless.
        * The type T is a struct containing one member for each directionless parameter of the hit
          action to be added. The member names must match the hit action parameter names, and their
          types must be the same as the corresponding hit action parameters.
        add_entry_if() takes the same arguments behind a condition, and PNA defines the effect as
        (condition) ? add_entry(...) : ADD_ENTRY_NOT_DONE.
        */
        auto methodName = function->expr->method->toString();
        bool conditional = methodName == "add_entry_if";
        size_t first = conditional ? 1 : 0;
        auto act = findContext<IR::P4Action>();
        ValidateAddOnMissMissAction(act, methodName);
        if (!act || !table) return;
        auto arguments = function->expr->arguments;
        BUG_CHECK(arguments->size() == first + 3, "%1%: expected %2% arguments", function,
                  first + 3);
        auto actionName = arguments->at(first)->expression->to<IR::StringLiteral>();
        if (actionName == nullptr) {
            ::P4::error(ErrorType::ERR_UNEXPECTED, "%1%: the action name must be a string literal",
                        methodName);
            return;
        }
        if (conditional) beginExternCondition(arguments->at(0)->expression);
        emitAddEntry(actionName->value, arguments->at(first + 1)->expression,
                     arguments->at(first + 2)->expression,
                     conditional ? "add_entry_if()"_cs : "add_entry()"_cs, conditional);
        if (conditional) {
            builder->blockEnd(true);
            if (addEntryResult != nullptr) {
                builder->emitIndent();
                builder->append("else ");
                builder->blockStart();
                builder->emitIndent();
                visit(addEntryResult);
                builder->append(" = P4TC_ADD_ENTRY_NOT_DONE");
                builder->endOfStatement(true);
                builder->blockEnd(true);
            } else {
                /* The block already is the statement, so no outer terminator. */
                builder->supressStatementSemi();
            }
        }
        return;
    }

    auto fname = function->expr->method->toString();

    if (fname == "skb_vlan_push" || fname == "skb_vlan_pop") {
        auto program = control->program;
        builder->emitIndent();
        builder->blockStart();
        // A tag that is still in the bytes moves the frame, and the frame
        // length tells how much of the parsed region moved with it.
        builder->emitIndent();
        builder->appendFormat("u32 ebpf_vlan_parsed = %s - (u8 *)%s",
                              program->headerStartVar.c_str(), program->packetStartVar.c_str());
        builder->endOfStatement(true);
        builder->emitIndent();
        builder->append("u32 ebpf_vlan_len = skb->len");
        builder->endOfStatement(true);
        if (fname == "skb_vlan_push") {
            if (function->expr->arguments->size() != 2) {
                ::P4::error("%1% takes exactly two arguments", fname);
                return;
            }
            builder->emitIndent();
            builder->append("long ebpf_vlan_ret = bpf_p4tc_skb_vlan_push(skb, (__u16)(");
            visit(function->expr->arguments->at(0));
            builder->append("), (__u16)(");
            visit(function->expr->arguments->at(1));
            builder->append("))");
            builder->endOfStatement(true);
        } else {
            if (function->expr->arguments->size() != 0) {
                ::P4::error("%1% takes no arguments", fname);
                return;
            }
            builder->emitIndent();
            builder->append("long ebpf_vlan_ret = bpf_p4tc_skb_vlan_pop(skb)");
            builder->endOfStatement(true);
        }
        builder->emitIndent();
        builder->append("if (ebpf_vlan_ret) ");
        builder->blockStart();
        builder->target->emitTraceMessage(builder, "Control: VLAN tag operation failed");
        builder->emitIndent();
        builder->appendFormat("return %s;\n", builder->target->abortReturnCode().c_str());
        builder->blockEnd(true);
        // The helper invalidates every packet pointer, so reload them from the
        // context. The tag bytes it inserted or removed belong to the region the
        // parser consumed.
        builder->emitIndent();
        builder->appendFormat("%v = %v", program->packetStartVar,
                              builder->target->dataOffset(program->model.CPacketName.toString()));
        builder->endOfStatement(true);
        builder->emitIndent();
        builder->appendFormat("%v = %v", program->packetEndVar,
                              builder->target->dataEnd(program->model.CPacketName.toString()));
        builder->endOfStatement(true);
        builder->emitIndent();
        builder->appendFormat("%v = (u8 *)%v + ebpf_vlan_parsed + (skb->len - ebpf_vlan_len)",
                              program->headerStartVar, program->packetStartVar);
        builder->endOfStatement(true);
        builder->blockEnd(true);
        return;
    }

    if (is_skb_meta_func(fname)) {
        if (fname == "skb_get_meta") {
            if (function->expr->arguments->size() != 0) {
                ::P4::error("skb_get_meta takes no arguments");
                return;
            }
            builder->emitIndent();
            builder->append("bpf_p4tc_skb_meta_get(skb,&sa->get,sizeof(sa->get))");
        } else if ((fname == "skb_set_tstamp") || (fname == "skb_set_mark") ||
                   (fname == "skb_set_tc_classid") || (fname == "skb_set_tc_index") ||
                   (fname == "skb_set_queue_mapping") || (fname == "skb_set_protocol")) {
            if (function->expr->arguments->size() != 1) {
                ::P4::error("%1% takes exactly one argument", fname);
                return;
            }
            builder->emitIndent();
            builder->appendFormat("bpf_p4tc_%s(skb,&sa->set,", fname.c_str());
            visit(function->expr->arguments->at(0));
            builder->append(")");
        } else if (fname == "skb_set_meta") {
            if (function->expr->arguments->size() != 0) {
                ::P4::error("skb_set_meta takes no arguments");
                return;
            }
            builder->emitIndent();
            builder->append("bpf_p4tc_skb_meta_set(skb,&sa->set,sizeof(sa->set))");
        } else {
            BUG_CHECK(0, "impossible method name in %1%", &__func__[0]);
            return;
        }
        (dynamic_cast<const EBPFControlPNA *>(control))->touched_skb_metadata = true;
        return;
    }
    processCustomExternFunction(function, EBPF::EBPFTypeFactory::instance);
}

void ControlBodyTranslatorPNA::processApply(const P4::ApplyMethod *method) {
    P4::ParameterSubstitution binding;
    cstring actionVariableName, msgStr;
    auto table = control->getTable(method->object->getName().name);
    BUG_CHECK(table != nullptr, "No table for %1%", method->expr);

    msgStr = absl::StrFormat("Control: applying %v", method->object->getName());
    builder->target->emitTraceMessage(builder, msgStr.c_str());

    builder->emitIndent();

    if (!saveAction.empty()) {
        actionVariableName = saveAction.at(saveAction.size() - 1);
        if (!actionVariableName.isNullOrEmpty()) {
            builder->appendFormat("unsigned int %s = 0;\n", actionVariableName.c_str());
            builder->emitIndent();
        }
    }
    builder->blockStart();

    BUG_CHECK(method->expr->arguments->size() == 0, "%1%: table apply with arguments", method);
    cstring keyname = "key"_cs;
    if (table->keyGenerator != nullptr) {
        builder->emitIndent();
        builder->appendLine("/* construct key */");
        builder->emitIndent();
        builder->appendLine("struct p4tc_table_entry_act_bpf_params__local params = {");
        builder->emitIndent();
        builder->appendLine("    .pipeid = p4tc_filter_fields.pipeid,");
        builder->emitIndent();
        auto tblId = tcIR->getTableId(method->object->getName().originalName);
        BUG_CHECK(tblId != 0, "Table ID not found");
        builder->appendFormat("    .tblid = %d", tblId);
        builder->newline();
        builder->emitIndent();
        builder->appendLine("};");
        builder->emitIndent();
        builder->appendFormat("struct %s %s", table->keyTypeName.c_str(), keyname.c_str());
        builder->endOfStatement(true);
        builder->emitIndent();
        builder->appendFormat("__builtin_memset(&%s, 0, sizeof(%s))", keyname.c_str(),
                              keyname.c_str());
        builder->endOfStatement(true);
        unsigned int keysize = tcIR->getTableKeysize(tblId);
        builder->emitIndent();
        builder->appendFormat("%s.keysz = %d;", keyname.c_str(), keysize);
        builder->newline();
        // Emit Keys
        for (auto c : table->keyGenerator->keyElements) {
            auto ebpfType = ::P4::get(table->keyTypes, c);
            cstring fieldName = ::P4::get(table->keyFieldNames, c);
            if (fieldName == nullptr || ebpfType == nullptr) continue;
            bool memcpy = false;
            EBPF::EBPFScalarType *scalar = nullptr;
            cstring swap;

            auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
            cstring isKeyBigEndian = tcTarget->getByteOrderFromAnnotation(c);
            cstring isDefnBigEndian = "HOST"_cs;
            if (auto mem = c->expression->to<IR::Member>()) {
                auto type = typeMap->getType(mem->expr, true);
                if (type->is<IR::Type_StructLike>()) {
                    auto field = type->to<IR::Type_StructLike>()->getField(mem->member);
                    isDefnBigEndian = tcTarget->getByteOrderFromAnnotation(field);
                }
            }

            bool primitive = true;
            if (ebpfType->is<EBPF::EBPFScalarType>()) {
                scalar = ebpfType->to<EBPF::EBPFScalarType>();
                unsigned width = scalar->implementationWidthInBits();
                memcpy = !EBPF::EBPFScalarType::generatesScalar(width);
                auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
                primitive = tcTarget->isPrimitiveByteAligned(scalar->implementationWidthInBits());

                if (isKeyBigEndian == "NETWORK" && isDefnBigEndian == "HOST") {
                    if (width <= 8) {
                        swap = ""_cs;  // single byte, nothing to swap
                    } else if (width <= 16) {
                        swap = "bpf_htons"_cs;
                    } else if (width <= 32) {
                        swap = "bpf_htonl"_cs;
                    } else if (width <= 64) {
                        swap = "bpf_htonll"_cs;
                    }
                    /* For width greater than 64 bit, there is no need of conversion.
                        and the value will be copied directly from memory.*/
                }
            }

            builder->emitIndent();
            if (!primitive) {
                builder->appendFormat("__builtin_memcpy(&(%v.%v), &(", keyname, fieldName);
                table->codeGen->visit(c->expression);
                builder->appendFormat("), %d)", scalar->bytesRequired());
            } else if (memcpy) {
                builder->appendFormat("__builtin_memcpy(&(%v.%v[0]), &(", keyname, fieldName);
                table->codeGen->visit(c->expression);
                builder->appendFormat("[0]), %d)", scalar->bytesRequired());
            } else {
                builder->appendFormat("%v.%v = ", keyname, fieldName);
                if (isKeyBigEndian == "NETWORK" && isDefnBigEndian == "HOST")
                    builder->appendFormat("%v(", swap);
                table->codeGen->visit(c->expression);
                if (isKeyBigEndian == "NETWORK" && isDefnBigEndian == "HOST") builder->append(")");
            }
            builder->endOfStatement(true);

            cstring msgStr, varStr;
            if (memcpy) {
                msgStr = absl::StrFormat("Control: key %v", c->expression);
                builder->target->emitTraceMessage(builder, msgStr.c_str());
            } else {
                msgStr = absl::StrFormat("Control: key %v=0x%%llx", c->expression);
                varStr = absl::StrFormat("(unsigned long long) %s.%s", keyname.c_str(),
                                         fieldName.c_str());
                builder->target->emitTraceMessage(builder, msgStr.c_str(), 1, varStr.c_str());
            }
        }
    }

    builder->emitIndent();
    builder->appendLine("struct p4tc_table_entry_act_bpf *act_bpf;");

    builder->emitIndent();
    builder->appendLine("/* value */");
    builder->emitIndent();
    cstring valueName = "value"_cs;
    builder->appendFormat("struct %s *%s = NULL", table->valueTypeName.c_str(), valueName.c_str());
    builder->endOfStatement(true);

    if (table->keyGenerator != nullptr) {
        builder->emitIndent();
        builder->appendLine("/* perform lookup */");
        builder->target->emitTraceMessage(builder, "Control: performing table lookup");
        builder->emitIndent();
        builder->appendLine(
            "act_bpf = bpf_p4tc_tbl_read(skb, &params, sizeof(params), &key, sizeof(key));");
        builder->emitIndent();
        builder->appendFormat("value = (struct %s *)act_bpf;", table->valueTypeName.c_str());
        builder->newline();
    }

    builder->emitIndent();
    builder->appendFormat("if (%s == NULL) ", valueName.c_str());
    builder->blockStart();

    builder->emitIndent();
    builder->appendLine("/* miss; find default action */");
    builder->target->emitTraceMessage(builder, "Control: Entry not found, going to default action");
    builder->emitIndent();
    builder->appendFormat("%s = 0", control->hitVariable.c_str());
    builder->endOfStatement(true);

    builder->blockEnd(false);
    builder->append(" else ");
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("%s = value->hit", control->hitVariable.c_str());
    builder->endOfStatement(true);
    builder->blockEnd(true);

    if (table->cacheEnabled()) {
        table->emitCacheUpdate(builder, keyname, valueName);
        builder->blockEnd(true);
    }

    builder->emitIndent();
    builder->appendFormat("if (%s != NULL) ", valueName.c_str());
    table->emitAction(builder, valueName, actionVariableName);
    toDereference.clear();
    builder->blockEnd(true);

    msgStr = absl::StrFormat("Control: %v applied", method->object->getName());
    builder->target->emitTraceMessage(builder, msgStr.c_str());
}

static void gen_skb_call_ctrl(const EBPFControlPNA *c, EBPF::CodeBuilder *b,
                              const P4::ExternMethod *m, ControlBodyTranslatorPNA *xlat) {
    EBPF::CodeGenInspector *inspector = xlat;

    c->touched_skb_metadata = true;
    gen_skb_call(b, m, inspector);
}

void ControlBodyTranslatorPNA::processMethod(const P4::ExternMethod *method) {
    auto decl = method->object;
    auto declType = method->originalExternType;
    cstring name = EBPF::EBPFObject::externalName(decl);
    auto pnaControl = dynamic_cast<const EBPFControlPNA *>(control);

    if (declType->name.name == "Register") {
        auto reg = pnaControl->getRegister(name);
        if (method->method->type->name == "write") {
            reg->emitRegisterWrite(builder, method, this);
        } else if (method->method->type->name == "read") {
            ::P4::warning(ErrorType::WARN_UNUSED, "This Register(%1%) read value is not used!",
                          name);
            reg->emitRegisterRead(builder, method, this, nullptr);
        }
        return;
    } else if (declType->name.name == "Counter") {
        auto counterMap = control->getCounter(name);
        auto pna_ctr = dynamic_cast<EBPFCounterPNA *>(counterMap);
        pna_ctr->emitMethodInvocation(builder, method, this);
        return;
    } else if (declType->name.name == "Meter") {
        auto meter = control->to<EBPF::EBPFControlPSA>()->getMeter(name);
        auto pna_meter = dynamic_cast<EBPFMeterPNA *>(meter);
        ::P4::warning(ErrorType::WARN_UNUSED, "This Meter (%1%) return value is not used!", name);
        pna_meter->emitExecute(builder, method, this, nullptr);
        return;
    } else if (declType->name.name == "Hash") {
        auto hash = pnaControl->getHash(name);
        hash->processMethod(builder, method->method->name.name, method->expr, this);
        return;
    } else if (declType->name.name == "tc_skb_metadata") {
        gen_skb_call_ctrl(pnaControl, builder, method, this);
        return;
    } else if (declType->name.name == "Random") {
        auto rand = pnaControl->getRandom(name);
        rand->processMethod(builder, method);
        return;
    } else {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "%1%: [C] [%2%] Unexpected method call",
                    method->expr, declType->name.name);
    }
}

bool ControlBodyTranslatorPNA::preorder(const IR::AssignmentStatement *a) {
    if (auto methodCallExpr = a->right->to<IR::MethodCallExpression>()) {
        auto mname = methodCallExpr->method->toString();
        if (mname == "is_net_port" || mname == "is_host_port") {
            builder->emitIndent();
            visit(a->left);
            builder->append(" = ");
            if (methodCallExpr->method->toString() == "is_net_port") {
                builder->append("bpf_p4tc_is_net_port(skb, ");
            } else {
                builder->append("bpf_p4tc_is_host_port(skb, ");
            }
            assert(methodCallExpr->arguments->size() == 1);
            visit(methodCallExpr->arguments->at(0));
            builder->append(");");
        } else if ((mname == "skb_get_tstamp") || (mname == "skb_get_mark") ||
                   (mname == "skb_get_tc_classid") || (mname == "skb_get_tc_index") ||
                   (mname == "skb_get_queue_mapping") || (mname == "skb_get_protocol") ||
                   (mname == "skb_get_tc_at_ingress") || (mname == "skb_get_from_ingress") ||
                   (mname == "skb_get_vlan_present") || (mname == "skb_get_vlan_tci") ||
                   (mname == "skb_get_vlan_proto")) {
            if (methodCallExpr->arguments->size() != 0) {
                ::P4::error("%1% takes no arguments", mname);
                return (false);
            }
            visit(a->left);
            builder->appendFormat(" = bpf_p4tc_%s(skb, &sa->get);", mname.c_str());
            return (false);
        }
        auto mi = P4::MethodInstance::resolve(methodCallExpr, control->program->refMap,
                                              control->program->typeMap);
        // Extern functions whose result may be assigned.
        if (auto externFunction = mi->to<P4::ExternFunction>(); externFunction != nullptr) {
            auto functionName = externFunction->method->toString();
            if (functionName == "add_entry" || functionName == "add_entry_if") {
                auto saved = addEntryResult;
                addEntryResult = a->left;
                processFunction(externFunction);
                addEntryResult = saved;
                return false;
            }
            // Keyed entry operation reporting a status.
            if (functionName == "read_entry_by_key" ||
                functionName == "set_entry_expire_time_by_key" ||
                functionName == "set_entry_expire_time_if_by_key" ||
                functionName == "write_entry_by_key") {
                auto saved = keyedEntryResult;
                keyedEntryResult = a->left;
                processFunction(externFunction);
                keyedEntryResult = saved;
                return false;
            }
        }
        auto ext = mi->to<P4::ExternMethod>();
        auto pnaControl = dynamic_cast<const EBPFControlPNA *>(control);
        if (ext == nullptr) {
            return false;
        }
        if (ext->originalExternType->name.name == "Register" && ext->method->type->name == "read") {
            cstring name = EBPF::EBPFObject::externalName(ext->object);
            auto reg = pnaControl->getRegister(name);
            reg->emitRegisterRead(builder, ext, this, a->left);
            return false;
        } else if (ext->originalExternType->name.name == "Hash") {
            cstring name = EBPF::EBPFObject::externalName(ext->object);
            auto hash = pnaControl->getHash(name);
            // Before assigning a value to a left expression we have to calculate a hash.
            // Then the hash value is stored in a registerVar variable.
            hash->calculateHash(builder, ext->expr, this);
            builder->emitIndent();
        } else if (ext->originalExternType->name.name == "Meter") {
            cstring name = EBPF::EBPFObject::externalName(ext->object);
            auto meter = control->to<EBPF::EBPFControlPSA>()->getMeter(name);
            auto pna_meter = dynamic_cast<EBPFMeterPNA *>(meter);
            pna_meter->emitExecute(builder, ext, this, a->left);
            return false;
        } else if (ext->originalExternType->name.name == "DirectMeter") {
            cstring name = EBPF::EBPFObject::externalName(ext->object);
            auto meter = table->getMeter(name);
            auto pna_meter = dynamic_cast<EBPFMeterPNA *>(meter);
            pna_meter->emitDirectMeterExecute(builder, ext, this, a->left);
            return false;
        } else if (ext->originalExternType->name.name == "Random") {
            cstring name = EBPF::EBPFObject::externalName(ext->object);
            auto rand = pnaControl->getRandom(name);
            auto ltype = typeMap->getType(a->left);
            rand->emitExecute(builder, this, ltype, a->left, a->right);
            return false;
        } else {
            return (false);
        }
    }
    auto ltype = typeMap->getType(a->left);
    builder->emitIndent();
    emitTCAssignmentEndianessConversion(ltype, a->left, a->right, nullptr);
    builder->endOfStatement();
    return false;
}
// =====================ActionTranslationVisitorPNA=============================
ActionTranslationVisitorPNA::ActionTranslationVisitorPNA(
    const EBPF::EBPFProgram *program, cstring valueName, const EBPF::EBPFTablePSA *table,
    const ConvertToBackendIR *tcIR, const IR::P4Action *act, bool isDefaultAction)
    : EBPF::CodeGenInspector(program->refMap, program->typeMap),
      EBPF::ActionTranslationVisitor(valueName, program),
      ControlBodyTranslatorPNA((const EBPFControlPNA *)program->as<EBPF::EBPFPipeline>().control,
                               tcIR, table),
      table(table),
      isDefaultAction(isDefaultAction) {
    this->tcIR = tcIR;
    action = act;
}

bool ActionTranslationVisitorPNA::preorder(const IR::PathExpression *pe) {
    if (isActionParameter(pe)) {
        return EBPF::ActionTranslationVisitor::preorder(pe);
    }
    return EBPF::ControlBodyTranslator::preorder(pe);
}

bool ActionTranslationVisitorPNA::isActionParameter(const IR::Expression *expression) const {
    if (auto path = expression->to<IR::PathExpression>())
        return EBPF::ActionTranslationVisitor::isActionParameter(path);
    else if (auto cast = expression->to<IR::Cast>())
        return isActionParameter(cast->expr);
    else
        return false;
}

cstring ActionTranslationVisitorPNA::getParamInstanceName(const IR::Expression *expression) const {
    if (auto cast = expression->to<IR::Cast>()) expression = cast->expr;

    if (isDefaultAction) {
        cstring actionName = action->name.originalName;
        auto paramStr =
            absl::StrFormat("p4tc_filter_fields.%v_%v_%v",
                            table->table->container->name.originalName, actionName, expression);
        return paramStr;
    } else {
        return EBPF::ActionTranslationVisitor::getParamInstanceName(expression);
    }
}

cstring ActionTranslationVisitorPNA::getParamName(const IR::PathExpression *expr) {
    if (isActionParameter(expr)) {
        return getParamInstanceName(expr);
    }
    return ControlBodyTranslatorPNA::getParamName(expr);
}

void ActionTranslationVisitorPNA::processMethod(const P4::ExternMethod *method) {
    auto declType = method->originalExternType;
    auto decl = method->object;
    BUG_CHECK(decl->is<IR::Declaration>(), "Extern has not been declared [A]: %1% (is a %2%)", decl,
              decl->node_type_name());
    auto instanceName = EBPF::EBPFObject::externalName(decl->to<IR::Declaration>());
    cstring name = EBPF::EBPFObject::externalName(decl);

    if (declType->name.name == "DirectCounter") {
        auto ctr = table->getDirectCounter(instanceName);
        auto pna_ctr = dynamic_cast<EBPFCounterPNA *>(ctr);
        if (pna_ctr != nullptr)
            pna_ctr->emitDirectMethodInvocation(builder, method, this->tcIR);
        else
            ::P4::error(ErrorType::ERR_NOT_FOUND,
                        "%1%: Table %2% does not own DirectCounter named %3%", method->expr,
                        table->table->container, instanceName);
    } else if (declType->name.name == "DirectMeter") {
        auto met = table->getMeter(instanceName);
        auto pna_meter = dynamic_cast<EBPFMeterPNA *>(met);
        if (pna_meter != nullptr) {
            ::P4::warning(ErrorType::WARN_UNUSED, "This Meter (%1%) return value is not used!",
                          name);
            pna_meter->emitDirectMeterExecute(builder, method, this, nullptr);
        } else {
            ::P4::error(ErrorType::ERR_NOT_FOUND,
                        "%1%: Table %2% does not own DirectMeter named %3%", method->expr,
                        table->table->container, instanceName);
        }
    } else {
        ControlBodyTranslatorPNA::processMethod(method);
    }
}

EBPF::ActionTranslationVisitor *EBPFTablePNA::createActionTranslationVisitor(
    cstring valueName, const EBPF::EBPFProgram *program, const IR::P4Action *action,
    bool isDefault) const {
    return new ActionTranslationVisitorPNA(program->checkedTo<EBPF::EBPFPipeline>(), valueName,
                                           this, tcIR, action, isDefault);
}

void EBPFTablePNA::validateKeys() const {
    if (keyGenerator == nullptr) return;

    auto lastKey = std::find_if(
        keyGenerator->keyElements.rbegin(), keyGenerator->keyElements.rend(),
        [](const IR::KeyElement *key) { return key->matchType->path->name.name != "selector"; });
    for (auto it : keyGenerator->keyElements) {
        auto mtdecl = program->refMap->getDeclaration(it->matchType->path, true);
        auto matchType = mtdecl->getNode()->checkedTo<IR::Declaration_ID>();
        if (matchType->name.name == P4::P4CoreLibrary::instance().lpmMatch.name) {
            if (it != *lastKey) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED,
                            "%1% field key must be at the end of whole key", it->matchType);
            }
        }
    }
}

// =====================DeparserHdrEmitTranslatorPNA=============================
DeparserHdrEmitTranslatorPNA::DeparserHdrEmitTranslatorPNA(const EBPF::EBPFDeparser *deparser)
    : EBPF::CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      EBPF::DeparserPrepareBufferTranslator(deparser),
      PnaCodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      deparser(deparser) {
    setName("DeparserHdrEmitTranslatorPNA");
}

bool DeparserHdrEmitTranslatorPNA::preorder(const IR::BlockStatement *s) {
    for (auto a : s->components) {
        if (a->is<IR::MethodCallStatement>()) {
            visit(a);
        }
    }
    return false;
}

bool DeparserHdrEmitTranslatorPNA::preorder(const IR::MethodCallStatement *s) {
    return EBPF::CodeGenInspector::preorder(s);
}

void DeparserHdrEmitTranslatorPNA::processMethod(const P4::ExternMethod *method) {
    // This method handles packet_out.emit() only and is intended to skip other externs
    if (method->method->name.name == p4lib.packetOut.emit.name) {
        auto decl = method->object;
        if (decl == deparser->packet_out) {
            auto expr = method->expr->arguments->at(0)->expression;
            auto exprType = deparser->program->typeMap->getType(expr);
            auto headerToEmit = exprType->to<IR::Type_Header>();
            if (headerToEmit == nullptr) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "Cannot emit a non-header type %1%", expr);
            }
            cstring msgStr;
            // XXX We can't just
            // builder->append("// emitting header
            // %s\n",exprType->to<IR::Type_Header>()->externalName()); because that produces no
            // output and no compile-time errors/warnings. I don't know what's wrong, but this is
            // possibly the worst failure mode available.
            builder->append("// emitting header ");
            builder->append(exprType->to<IR::Type_Header>()->externalName());
            builder->newline();
            builder->emitIndent();
            builder->append("if (");
            this->visit(expr);
            builder->append(".ebpf_valid) ");
            builder->blockStart();
            in_var = headerToEmit->variable();
            auto program = deparser->program;
            if (!in_var && !hasVarbit) {
                unsigned int width = headerToEmit->width_bits();
                msgStr = absl::StrFormat("Deparser: emitting header %s", expr->toString().c_str());
                builder->target->emitTraceMessage(builder, msgStr.c_str());
                builder->emitIndent();
                builder->appendFormat(
                    "if (%s < %s + BYTES(%s + %d)) ", program->packetEndVar.c_str(),
                    program->packetStartVar.c_str(), program->offsetVar.c_str(), width);
                builder->blockStart();
                builder->target->emitTraceMessage(builder,
                                                  "Deparser: invalid packet (packet too short)");
                builder->emitIndent();
                // We immediately return instead of jumping to reject state.
                // It avoids reaching BPF_COMPLEXITY_LIMIT_JMP_SEQ.
                builder->appendFormat("return %s;", builder->target->abortReturnCode().c_str());
                builder->newline();
                builder->blockEnd(true);
            }
            builder->emitIndent();
            builder->newline();
            unsigned alignment = 0;
            for (size_t fieldIndex = 0; fieldIndex < headerToEmit->fields.size(); ++fieldIndex) {
                auto f = headerToEmit->fields.at(fieldIndex);
                auto ftype = deparser->program->typeMap->getType(f);
                auto etype = EBPF::EBPFTypeFactory::instance->create(ftype);
                auto et = etype->to<EBPF::IHasWidth>();
                if (et == nullptr) {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                                "Only headers with fixed widths supported %1%", f);
                    return;
                }
                bool noEndiannessConversion = false;
                if (const auto *anno = f->getAnnotation(ParseTCAnnotations::tcType)) {
                    cstring value = anno->getExpr(0)->checkedTo<IR::StringLiteral>()->value;
                    noEndiannessConversion = value == "macaddr" || value == "ipv4" ||
                                             value == "ipv6" || value == "be16" ||
                                             value == "be32" || value == "be64";
                }
                emitField(builder, f->name, expr, alignment, etype, noEndiannessConversion);
                alignment += et->widthInBits();
                alignment %= 8;
            }
            builder->blockEnd(true);
        } else {
            BUG("emit() should only be invoked for packet_out");
        }
    }
}

void DeparserHdrEmitTranslatorPNA::emitField(EBPF::CodeBuilder *builder, cstring field,
                                             const IR::Expression *hdrExpr, unsigned int alignment,
                                             EBPF::EBPFType *type, bool noEndiannessConversion) {
    auto program = deparser->program;

    auto et = type->to<EBPF::IHasWidth>();
    if (et == nullptr) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "Only headers with fixed widths supported %1%", hdrExpr);
        return;
    }
    unsigned widthToEmit = et->widthInBits();
    if (widthToEmit == 0) return;  // A zero-width field takes no packet bits.
    unsigned emitSize = 0;
    cstring swap = ""_cs, msgStr;
    auto tcTarget = dynamic_cast<const P4TCTarget *>(builder->target);
    bool isPrimitive = tcTarget->isPrimitiveByteAligned(widthToEmit);

    if (widthToEmit <= 64) {
        if (program->options.emitTraceMessages) {
            builder->emitIndent();
            builder->blockStart();
            builder->emitIndent();
            builder->append("u64 tmp = ");
            visit(hdrExpr);
            builder->appendFormat(".%s", field.c_str());
            builder->endOfStatement(true);
            msgStr = absl::StrFormat("Deparser: emitting field %v=0x%%llx (%u bits)", field,
                                     widthToEmit);
            builder->target->emitTraceMessage(builder, msgStr.c_str(), 1, "tmpAD");
            builder->blockEnd(true);
        }
    } else {
        msgStr = absl::StrFormat("Deparser: emitting field %v (%u bits)", field, widthToEmit);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
    }

    if (widthToEmit <= 8) {
        emitSize = 8;
    } else if (widthToEmit <= 16) {
        swap = "bpf_htons"_cs;
        emitSize = 16;
    } else if (widthToEmit <= 32) {
        swap = "htonl"_cs;
        emitSize = 32;
    } else if (widthToEmit <= 64) {
        swap = "htonll"_cs;
        emitSize = 64;
    }
    unsigned shift =
        widthToEmit < 8 ? (emitSize - alignment - widthToEmit) : (emitSize - widthToEmit);

    if (hasVarbit && !type->as<EBPF::EBPFScalarType>().isvariable) {
        builder->emitIndent();
        if (widthToEmit & 7)
            builder->appendFormat("if (%s < %s + BYTES(%s) + BYTES_ROUND_UP(%d)) ",
                                  program->packetEndVar.c_str(), program->packetStartVar.c_str(),
                                  program->offsetVar.c_str(), widthToEmit);
        else
            builder->appendFormat("if (%s < %s + BYTES(%s) + BYTES(%d)) ",
                                  program->packetEndVar.c_str(), program->packetStartVar.c_str(),
                                  program->offsetVar.c_str(), widthToEmit);
        builder->appendFormat("return TC_ACT_SHOT;");
        builder->newline();
    }
    if (!hasVarbit) hasVarbit = in_var;

    if (!swap.isNullOrEmpty() && !noEndiannessConversion) {
        if (!isPrimitive) {
            builder->emitIndent();
            cstring storePrimitive =
                widthToEmit < 32 ? "storePrimitive32"_cs : "storePrimitive64"_cs;
            cstring getPrimitive = widthToEmit < 32 ? "getPrimitive32"_cs : "getPrimitive64"_cs;
            builder->appendFormat("%v((u8 *)&", storePrimitive);
            visit(hdrExpr);
            builder->appendFormat(".%v, %d, (%v(%v(", field, widthToEmit, swap, getPrimitive);
            visit(hdrExpr);
            builder->appendFormat(".%v, %d)", field, widthToEmit);
            if (shift != 0) builder->appendFormat(" << %d", shift);
            builder->append(")))");
            builder->endOfStatement(true);
        } else {
            builder->emitIndent();
            visit(hdrExpr);
            builder->appendFormat(".%v = %v(", field, swap);
            visit(hdrExpr);
            builder->appendFormat(".%v", field);
            if (shift != 0) builder->appendFormat(" << %d", shift);
            builder->append(")");
            builder->endOfStatement(true);
        }
    }
    if (type->type->variable()) {
        builder->emitIndent();
        builder->append("#define WRITE(n) do { \\\n");
        builder->append(
            "        if ((u8*)ebpf_packetEnd < (u8 *)pkt + BYTES(ebpf_packetOffsetInBits) + (n) "
            "+ 1) \\\n");
        builder->append("            return TC_ACT_SHOT; \\\n");
        builder->append("        else { \\\n");
        builder->append("            ebpf_byte = ((char*)(&");
        visit(hdrExpr);
        builder->appendFormat(".%v.data))[(n)]; \\\n", field);
        builder->append(
            "            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + (n), "
            "(ebpf_byte)); \\\n");
        builder->append("        } \\\n");
        builder->append("    } while (0)\n");
        builder->emitIndent();
        builder->append("switch (");
        visit(hdrExpr);
        builder->appendFormat(".%v.curwidth >> 3) ", field);
        builder->blockStart();
    }

    // The last byte holds only the bits left over after the whole bytes. They sit
    // at the top of that byte if the conversion above left-justified the field,
    // and at the bottom otherwise.
    unsigned lastByte = (widthToEmit - 1) / 8;
    unsigned bitsInLastByte = widthToEmit - lastByte * 8;
    bool leftJustified = !swap.isNullOrEmpty() && !noEndiannessConversion;
    for (int i = lastByte; i >= 0; i--) {
        builder->emitIndent();
        if (type->type->variable()) {
            builder->appendFormat("case %d: WRITE(%d);\n", i + 1, i);
        } else {
            builder->appendFormat("%s = ((char*)(&", program->byteVar.c_str());
            visit(hdrExpr);
            builder->appendFormat(".%v))[%d]", field, i);
            builder->endOfStatement(true);
            bool isLastByte = static_cast<unsigned>(i) == lastByte;
            unsigned bitsInByte = isLastByte ? bitsInLastByte : 8;
            unsigned topBit = isLastByte && !leftJustified ? bitsInLastByte : 8;
            unsigned freeBits = 8 - alignment;
            unsigned bitsHere = bitsInByte > freeBits ? freeBits : bitsInByte;
            unsigned bitsInNext = bitsInByte - bitsHere;
            builder->emitIndent();
            if (alignment == 0 && bitsHere == 8) {  // write whole byte
                builder->appendFormat("write_byte(%s, BYTES(%s) + %d, (%s))",
                                      program->packetStartVar.c_str(), program->offsetVar.c_str(),
                                      i,  // do not reverse byte order
                                      program->byteVar.c_str());
            } else {  // write partial
                builder->appendFormat("write_partial_ex(%s + BYTES(%s) + %d, %d, %d, (%s >> %d))",
                                      program->packetStartVar.c_str(), program->offsetVar.c_str(),
                                      i,  // do not reverse byte order
                                      bitsHere, 8 - alignment - bitsHere, program->byteVar.c_str(),
                                      topBit - bitsHere);
            }
            builder->endOfStatement(true);
            if (bitsInNext > 0) {
                builder->emitIndent();
                builder->appendFormat(
                    "write_partial_ex(%s + BYTES(%s) + %d + 1, %d, %d, (%s >> %d))",
                    program->packetStartVar.c_str(), program->offsetVar.c_str(),
                    i,  // do not reverse byte order
                    bitsInNext, 8 - bitsInNext, program->byteVar.c_str(),
                    topBit - bitsHere - bitsInNext);
                builder->endOfStatement(true);
            }
        }
    }
    if (type->type->variable()) {
        builder->blockEnd(true);
        builder->append("#undef WRITE\n");
    }
    builder->emitIndent();
    builder->appendFormat("%s += ", program->offsetVar.c_str());
    if (type->type->variable()) {
        visit(hdrExpr);
        builder->appendFormat(".%v.curwidth", field);
    } else {
        builder->appendFormat("%d", widthToEmit);
    }
    builder->endOfStatement(true);
    builder->newline();
}

EBPF::EBPFHashAlgorithmPSA *EBPFHashAlgorithmTypeFactoryPNA::create(
    int type, const EBPF::EBPFProgram *program, cstring name) {
    if (type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::CRC16) {
        return new HashAlgorithmPNA(program, name, 16);
    } else if (type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::CRC32) {
        return new HashAlgorithmPNA(program, name, 32);
    }

    return nullptr;
}

EBPF::EBPFHashAlgorithmPSA *EBPFChecksumAlgorithmTypeFactoryPNA::create(
    int type, const EBPF::EBPFProgram *program, cstring name) {
    if (type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::CRC16) {
        return new CRCChecksumAlgorithmPNA(program, name, 16);
    } else if (type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::CRC32) {
        return new CRCChecksumAlgorithmPNA(program, name, 32);
    } else if (type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::ONES_COMPLEMENT16 ||
               type == EBPF::EBPFHashAlgorithmPSA::HashAlgorithm::TARGET_DEFAULT) {
        return new InternetChecksumAlgorithmPNA(program, name);
    }

    return nullptr;
}

bool ControlBodyTranslatorPNA::preorder(const IR::Concat *e) {
    auto lt = e->left->type->to<IR::Type_Bits>();
    if (lt) {
        auto rt = e->right->type->to<IR::Type_Bits>();
        if (rt) {
            auto lbits = lt->width_bits();
            auto rbits = rt->width_bits();
            if (lbits + rbits > 64) {
                builder->appendFormat("concat_%d_%d(", lbits, rbits);
                getBitAlignment(e->left);
                builder->append(",");
                getBitAlignment(e->right);
                builder->append(")");
            } else {
                builder->append("(((");
                getBitAlignment(e->left);
                builder->appendFormat(")<<%d)|(", rbits);
                getBitAlignment(e->right);
                builder->append("))");
            }
            return (false);
        }
    }
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Constant *expression) {
    unsigned width = EBPF::EBPFInitializerUtils::ebpfTypeWidth(typeMap, expression);

    if (EBPF::EBPFScalarType::generatesScalar(width)) {
        builder->append(Util::toString(expression->value, 0, false, expression->base));
        return true;
    }

    cstring str = EBPF::EBPFInitializerUtils::genHexStr(expression->value, width, expression);
    builder->appendFormat("(struct internal_bit_%u){{", width);
    for (size_t i = 0; i < str.size() / 2; ++i)
        builder->appendFormat("%s 0x%v", i ? "," : "", str.substr(2 * i, 2));
    builder->append(" }}");

    return false;
}

bool ControlBodyTranslatorPNA::arithCommon(const IR::Operation_Binary *e, const char *smallop,
                                           const char *bigop) {
    if (emitTCUnsignedArithmetic(e)) return false;
    auto lt = e->left->type->to<IR::Type_Bits>();
    if (lt) {
        auto rt = e->right->type->to<IR::Type_Bits>();
        if (rt) {
            auto lbits = lt->width_bits();
            if (lbits <= 64) {
                visitHostOrder(e->left);
                builder->appendFormat(" %s ", smallop);
                visitHostOrder(e->right);
            } else {
                builder->appendFormat("%s_%u(", bigop, lbits);
                visitHostOrder(e->left);
                builder->append(", ");
                visitHostOrder(e->right);
                builder->append(")");
            }
            return (false);
        }
    }
    return (false);
}

bool ControlBodyTranslatorPNA::sarithCommon(const IR::Operation_Binary *e, const char *op) {
    auto lt = e->left->type->to<IR::Type_Bits>();
    if (lt) {
        auto rt = e->right->type->to<IR::Type_Bits>();
        auto lbits = lt->width_bits();
        if (rt) {
            assert((lt->width_bits() == rt->width_bits()) && (lt->isSigned == rt->isSigned));
            builder->appendFormat("%s_%u(", op, lbits);
            visitHostOrder(e->left);
            builder->append(", ");
            visitHostOrder(e->right);
            builder->append(")");
            return (false);
        }
    }
    return (false);
}

bool ControlBodyTranslatorPNA::bigXSmallMul(const IR::Expression *big, const IR::Constant *small) {
    assert(big->type->is<IR::Type_Bits>());
    auto bw = big->type->to<IR::Type_Bits>()->width_bits();
    assert(bw > 64);
    builder->appendFormat("bxsmul_%d_%u(", bw, static_cast<unsigned int>(small->value));
    getBitAlignment(big);
    builder->appendFormat(")");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Add *e) { return (arithCommon(e, "+", "add")); }

bool ControlBodyTranslatorPNA::preorder(const IR::Sub *e) { return (arithCommon(e, "-", "sub")); }

bool ControlBodyTranslatorPNA::preorder(const IR::Mul *e) {
    const IR::Constant *cx;

    cx = e->left->to<IR::Constant>();
    if (cx && (cx->value >= 0) && (cx->value < (1U << 22))) {
        auto rt = e->right->type->to<IR::Type_Bits>();
        if (rt && (rt->width_bits() > 64)) {
            return (bigXSmallMul(e->right, cx));
        }
    }
    cx = e->right->to<IR::Constant>();
    if (cx && (cx->value >= 0) && (cx->value < (1U << 22))) {
        auto rt = e->left->type->to<IR::Type_Bits>();
        if (rt && (rt->width_bits() > 64)) {
            return (bigXSmallMul(e->left, cx));
        }
    }
    return (arithCommon(e, "*", "mul"));
}

bool ControlBodyTranslatorPNA::preorder(const IR::Cast *e) {
    assert(e->type->is<IR::Type_Bits>());
    assert(e->expr->type->is<IR::Type_Bits>());
    auto fw = e->expr->type->to<IR::Type_Bits>()->width_bits();
    auto tw = e->type->to<IR::Type_Bits>()->width_bits();
    if (fw == tw) {
        visit(e->expr);
        return (false);
    }
    if ((fw <= 64) && (tw <= 64)) {
        builder->append("(u64)(");
        getBitAlignment(e->expr);
        if (tw < fw) builder->appendFormat(" & %lluu", (1ULL << tw) - 1ULL);
        builder->append(")");
    } else {
        const IR::Expression *exp;
        if (auto cast = e->expr->to<IR::Cast>())
            exp = cast->expr;
        else
            exp = e->expr;

        builder->appendFormat("cast_%d_to_%d(", fw, tw);
        /* The cast function to a value of size >= 64-bits expects the argument
         * to be in host endian, so we need to convert network endian values
         */
        visitHostOrder(e->expr);
        builder->append(")");
    }
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Neg *e) {
    assert(e->type->is<IR::Type_Bits>());
    auto w = e->type->to<IR::Type_Bits>()->width_bits();
    if (w <= 64) return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));

    builder->appendFormat("neg_%d(", w);
    getBitAlignment(e->expr);
    builder->append(")");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Cmpl *e) {
    assert(e->type->is<IR::Type_Bits>());
    auto w = e->type->to<IR::Type_Bits>()->width_bits();
    if (w <= 64) return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));

    builder->appendFormat("not_%d(", w);
    getBitAlignment(e->expr);
    builder->append(")");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Shl *e) {
    assert(e->type->is<IR::Type_Bits>());
    auto lw = e->type->to<IR::Type_Bits>()->width_bits();
    auto ec = e->right->to<IR::Constant>();
    if (ec) {
        if (lw <= 64) {
            return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
        } else if (ec->value < lw) {
            builder->appendFormat("shl_%u_c_%u(", lw, static_cast<unsigned int>(ec->value));
            getBitAlignment(e->left);
            builder->append(")");
        } else {
            builder->appendFormat("(struct internal_bit_%u){0}", lw);
        }
    } else if (e->right->type->is<IR::Type_Bits>()) {
        auto rw = e->right->type->to<IR::Type_Bits>()->width_bits();
        if ((lw <= 64) && (rw <= 64)) {
            return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
        } else {
            builder->appendFormat("shl_%d_x_%d(", lw, rw);
            getBitAlignment(e->left);
            builder->append(",");
            getBitAlignment(e->right);
            builder->append(")");
        }
    } else {
        return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
    }
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Shr *e) {
    assert(e->type->is<IR::Type_Bits>());
    auto lw = e->type->to<IR::Type_Bits>()->width_bits();
    auto signc = e->type->to<IR::Type_Bits>()->isSigned ? 'a' : 'l';
    auto ec = e->right->to<IR::Constant>();
    if (ec) {
        if (lw <= 64) {
            return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
        } else if (ec->value < lw) {
            builder->appendFormat("shr%c_%u_c_%u(", signc, lw,
                                  static_cast<unsigned int>(ec->value));
            getBitAlignment(e->left);
            builder->append(")");
        } else {
            builder->appendFormat("(struct internal_bit_%u){0}", lw);
        }
    } else if (e->right->type->is<IR::Type_Bits>()) {
        auto rw = e->right->type->to<IR::Type_Bits>()->width_bits();
        if ((lw <= 64) && (rw <= 64)) {
            return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
        } else {
            builder->appendFormat("shr%c_%d_x_%d(", signc, lw, rw);
            getBitAlignment(e->left);
            builder->append(",");
            getBitAlignment(e->right);
            builder->append(")");
        }
    } else {
        return (static_cast<EBPF::CodeGenInspector *>(this)->preorder(e));
    }
    return (false);
}

// Left-justifies a signed operand narrower than its C type, so that the P4 sign
// bit becomes the C sign bit. The shift is done unsigned to stay defined for
// negative constants, and the signed cast follows it so that integer promotion
// cannot keep bits above the C width.
static void emitSignedCmpOperand(ControlBodyTranslatorPNA *cbt, EBPF::CodeBuilder *bld,
                                 const IR::Expression *operand, unsigned width) {
    unsigned cw = width <= 8 ? 8 : width <= 16 ? 16 : width <= 32 ? 32 : 64;
    if (width == cw) {
        bld->appendFormat("((s%u)(", cw);
        cbt->visitHostOrder(operand);
        bld->append("))");
    } else {
        bld->appendFormat("((s%u)((u%u)(", cw, cw);
        cbt->visitHostOrder(operand);
        bld->appendFormat(")<<%u))", cw - width);
    }
}

static void gen_cmp(ControlBodyTranslatorPNA *cbt, EBPF::CodeBuilder *bld,
                    const IR::Operation_Binary *e, const char *small, const char *large) {
    auto lt = e->left->type->to<IR::Type_Bits>();
    if (lt == nullptr) {
        bld->append("(");
        cbt->visit(e->left);
        bld->appendFormat(") %s (", small);
        cbt->visit(e->right);
        bld->append(")");
        return;
    }
    assert(e->right->type->to<IR::Type_Bits>());
    auto w = lt->width_bits();
    assert(w == e->right->type->to<IR::Type_Bits>()->width_bits());
    assert(lt->isSigned == e->right->type->to<IR::Type_Bits>()->isSigned);
    if (w > 64) {
        bld->appendFormat("cmp_%s_%u_%s(", lt->isSigned ? "s" : "u", w, large);
        cbt->visit(e->left);
        bld->append(',');
        cbt->visit(e->right);
        bld->append(')');
        return;
    }
    bool isEquality = small[0] == '=' || small[0] == '!';
    bool isByteWidth = w == 8 || w == 16 || w == 32 || w == 64;
    if (lt->isSigned && (!isEquality || !isByteWidth)) {
        emitSignedCmpOperand(cbt, bld, e->left, w);
        bld->appendFormat("%s", small);
        emitSignedCmpOperand(cbt, bld, e->right, w);
    } else if (isEquality && cbt->isNetworkOrder(e->left) && cbt->isNetworkOrder(e->right)) {
        // Equal network-order values have equal bytes, so no conversion is needed.
        cbt->getBitAlignment(e->left);
        bld->appendFormat("%s", small);
        cbt->getBitAlignment(e->right);
    } else {
        cbt->visitHostOrder(e->left);
        bld->appendFormat("%s", small);
        cbt->visitHostOrder(e->right);
    }
}

bool ControlBodyTranslatorPNA::preorder(const IR::Equ *e) {
    gen_cmp(this, builder, e, "==", "eq");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Neq *e) {
    gen_cmp(this, builder, e, "!=", "ne");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Lss *e) {
    gen_cmp(this, builder, e, "<", "lt");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Leq *e) {
    gen_cmp(this, builder, e, "<=", "le");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Grt *e) {
    gen_cmp(this, builder, e, ">", "gt");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::Geq *e) {
    gen_cmp(this, builder, e, ">=", "ge");
    return (false);
}

bool ControlBodyTranslatorPNA::preorder(const IR::BAnd *e) {
    return (arithCommon(e, "&", "bitand"));
}

bool ControlBodyTranslatorPNA::preorder(const IR::BOr *e) { return (arithCommon(e, "|", "bitor")); }

bool ControlBodyTranslatorPNA::preorder(const IR::BXor *e) {
    return (arithCommon(e, "^", "bitxor"));
}

bool ControlBodyTranslatorPNA::preorder(const IR::AddSat *e) { return (sarithCommon(e, "addsat")); }

bool ControlBodyTranslatorPNA::preorder(const IR::SubSat *e) { return (sarithCommon(e, "subsat")); }

bool ControlBodyTranslatorPNA::isNetworkOrder(const IR::Expression *e) {
    return dynamic_cast<const P4TCTarget *>(builder->target)
               ->getByteOrder(typeMap, findContext<IR::P4Action>(), e) == "NETWORK";
}

void ControlBodyTranslatorPNA::visitHostOrder(const IR::Expression *e) {
    if (isNetworkOrder(e)) {
        emitAndConvertByteOrder(e, "HOST"_cs);
    } else {
        getBitAlignment(e);
    }
}

}  // namespace P4::TC
