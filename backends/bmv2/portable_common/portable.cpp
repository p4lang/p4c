// Copyright 2024 Marvell Technology, Inc.
// SPDX-FileCopyrightText: 2024 Marvell Technology, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "portable.h"

#include <set>

#include "frontends/common/model.h"
#include "frontends/p4/cloner.h"

namespace P4::BMV2 {

using namespace P4::literals;

void PortableCodeGenerator::createStructLike(ConversionContext *ctxt, const IR::Type_StructLike *st,
                                             P4::PortableProgramStructure *structure) {
    CHECK_NULL(st);
    cstring name = st->controlPlaneName();
    unsigned max_length = 0;  // for variable-sized headers
    unsigned varbit_width = 0;
    bool varbitFound = false;
    auto fields = new Util::JsonArray();
    LOG5("In createStructLike with struct " << st->toString());
    for (auto f : st->fields) {
        auto field = new Util::JsonArray();
        auto ftype = structure->typeMap->getType(f, false);
        if (ftype == nullptr) {
            auto typeName = f->type->to<IR::Type_Name>();
            CHECK_NULL(typeName);
            ftype = structure->refMap->getDeclaration(typeName->path, true)->to<IR::Type>();
        }
        LOG5("Iterating field with field " << f << " and type " << ftype->toString());
        if (ftype->to<IR::Type_StructLike>()) {
            BUG("%1%: nested structure", st);
        } else if (ftype->is<IR::Type_Boolean>()) {
            field->append(f->name.name);
            field->append(1);
            field->append(false);
            max_length += 1;
        } else if (auto type = ftype->to<IR::Type_Bits>()) {
            field->append(f->name.name);
            field->append(type->size);
            field->append(type->isSigned);
            max_length += type->size;
        } else if (auto type = ftype->to<IR::Type_Varbits>()) {
            varbit_width = type->size;
            field->append(f->name.name);
            max_length += type->size;
            field->append("*");
            if (varbitFound)
                ::P4::error(ErrorType::ERR_UNSUPPORTED,
                            "%1%: headers with multiple varbit fields are not supported", st);
            varbitFound = true;
        } else if (ftype->is<IR::Type_Error>()) {
            field->append(f->name.name);
            field->append(error_width);
            field->append(false);
            max_length += error_width;
        } else if (ftype->to<IR::Type_Array>()) {
            BUG("%1%: nested stack", st);
        } else {
            BUG("%1%: unexpected type for %2%.%3%", ftype, st, f->name);
        }
        fields->append(field);
    }
    // Only metadata can be padded without changing packet layout.
    unsigned padding = max_length % 8;
    if (padding != 0) {
        if (st->is<IR::Type_Header>()) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "%1%: Found header with fields totaling %2% bits."
                        "  BMv2 target only supports headers with fields"
                        " totaling a multiple of 8 bits.",
                        st, max_length);
        } else if (st->is<IR::Type_Struct>()) {
            cstring name = structure->refMap->newName("_padding");
            auto field = new Util::JsonArray();
            field->append(name);
            field->append(8 - padding);
            field->append(false);
            fields->append(field);
        } else {
            BUG("%1%: Found struct-like object with fields totaling %2% bits."
                "  This type is not expected here.  Add a case to handle it."
                "  BMv2 target only supports headers with fields"
                " totaling a multiple of 8 bits.",
                st, max_length);
        }
    }

    // BMv2 constructs headers with an empty varbit field. The fixed fields must
    // therefore also be byte-aligned, independently of the declared maximum.
    // Its parser rejects non-byte-aligned runtime lengths with ParserInvalidArgument.
    unsigned fixed_width = max_length - varbit_width;
    if (st->is<IR::Type_Header>() && padding == 0 && fixed_width % 8 != 0) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: Found header with fixed fields totaling %2% bits."
                    "  BMv2 target only supports headers with fixed fields"
                    " totaling a multiple of 8 bits.",
                    st, fixed_width);
    }

    unsigned max_length_bytes = max_length / 8 + (padding != 0);
    if (!varbitFound) {
        // ignore
        max_length = 0;
        max_length_bytes = 0;
    }
    ctxt->json->add_header_type(name, fields, max_length_bytes);
}

void PortableCodeGenerator::createTypes(ConversionContext *ctxt,
                                        P4::PortableProgramStructure *structure) {
    for (auto kv : structure->header_types) createStructLike(ctxt, kv.second, structure);
    for (auto kv : structure->metadata_types) createStructLike(ctxt, kv.second, structure);
    for (auto kv : structure->header_union_types) {
        auto st = kv.second;
        auto fields = new Util::JsonArray();
        for (auto field_info : structure->header_union_fields.at(kv.first)) {
            auto field = new Util::JsonArray();
            field->append(field_info.first);
            field->append(field_info.second);
            fields->append(field);
        }
        ctxt->json->add_union_type(st->name, fields);
    }
    for (const auto &[decl, code] : structure->errorCodesMap) {
        ctxt->json->add_error(decl->toString(), code);
    }
    /* TODO */
    // add enums to json
}

void PortableCodeGenerator::createScalars(ConversionContext *ctxt,
                                          P4::PortableProgramStructure *structure) {
    if (structure->scalars.empty() && structure->scalarMetadataFields.empty()) return;
    // We may have items in scalarMetadataFields but not scalars
    auto name = structure->scalars.empty() ? "scalars"_cs : structure->scalars.begin()->first;
    ctxt->json->add_metadata("scalars_t"_cs, name);
    ctxt->json->add_header_type("scalars_t"_cs);
    unsigned max_length = 0;
    auto add_field = [&](cstring name, const P4::IR::Declaration *decl) {
        auto field = new Util::JsonArray();
        auto ftype = structure->typeMap->getType(decl, true);
        if (auto type = ftype->to<IR::Type_Bits>()) {
            field->append(name);
            max_length += type->size;
            field->append(type->size);
            field->append(type->isSigned);
        } else if (ftype->is<IR::Type_Boolean>()) {
            field->append(name);
            max_length += 1;
            field->append(1);
            field->append(false);
        } else if (ftype->is<IR::Type_Error>()) {
            // Treat as bit<32>, the same as the program structure pass and the v1model back end.
            field->append(name);
            max_length += 32;
            field->append(32);
            field->append(false);
        } else {
            BUG("%1%: unexpected type %2% for scalar field", decl, ftype);
        }
        ctxt->json->add_header_field("scalars_t"_cs, field);
    };
    for (auto kv : structure->scalars) {
        LOG5("Adding a scalar field " << kv.second << " to generated json");
        add_field(kv.second->name.name, kv.second);
    }
    // also output the scalar metadata fields
    for (auto kv : structure->scalarMetadataFields) {
        LOG5("Adding a scalar metadata field " << kv.second << " to generated json");
        add_field(kv.second, kv.first);
    }
    // must add padding
    unsigned padding = max_length % 8;
    if (padding != 0) {
        cstring name = structure->refMap->newName("_padding");
        auto field = new Util::JsonArray();
        field->append(name);
        field->append(8 - padding);
        field->append(false);
        ctxt->json->add_header_field("scalars_t"_cs, field);
    }
}

void PortableCodeGenerator::createHeaders(ConversionContext *ctxt,
                                          P4::PortableProgramStructure *structure) {
    for (auto kv : structure->headers) {
        auto type = kv.second->type->to<IR::Type_StructLike>();
        ctxt->json->add_header(type->controlPlaneName(), kv.second->name);
    }
    for (auto kv : structure->metadata) {
        auto type = kv.second->type->to<IR::Type_StructLike>();
        ctxt->json->add_metadata(type->controlPlaneName(), kv.second->name);
    }
    for (auto kv : structure->header_stacks) {
        auto stack_decl = kv.second;
        auto stack = structure->typeMap->getType(stack_decl, true)->to<IR::Type_Array>();
        CHECK_NULL(stack);

        auto element_type =
            structure->typeMap->getTypeType(stack->elementType, true)->to<IR::Type_Header>();
        CHECK_NULL(element_type);

        const auto stack_name = stack_decl->controlPlaneName();
        const auto header_type = element_type->controlPlaneName();

        std::vector<unsigned> ids;
        ids.reserve(stack->getSize());

        for (unsigned index = 0; index < stack->getSize(); ++index) {
            cstring element_name = stack_name + "[" + Util::toString(index) + "]";

            ids.push_back(ctxt->json->add_header(header_type, element_name));
        }

        ctxt->json->add_header_stack(header_type, stack_name, stack->getSize(), ids);
    }
    for (auto kv : structure->header_unions) {
        auto header_name = kv.first;
        auto header_type = kv.second->to<IR::Type_StructLike>()->controlPlaneName();
        // We have to add separately a header instance for all
        // headers in the union.  Each instance will be named with
        // a prefix including the union name, e.g., "u.h"
        Util::JsonArray *fields = new Util::JsonArray();
        for (auto field_info :
             structure->header_union_fields.at(kv.second->to<IR::Type_HeaderUnion>()->getName())) {
            auto h_name = header_name + "." + field_info.first;
            unsigned id = ctxt->json->add_header(field_info.second, h_name);
            fields->append(id);
        }
        ctxt->json->add_union(header_type, fields, header_name);
    }
    for (auto kv : structure->header_union_stacks) {
        auto stack_decl = kv.second;
        auto stack = structure->typeMap->getType(stack_decl, true)->to<IR::Type_Array>();
        CHECK_NULL(stack);
        auto union_type =
            structure->typeMap->getTypeType(stack->elementType, true)->to<IR::Type_HeaderUnion>();
        CHECK_NULL(union_type);
        const auto stack_name = stack_decl->controlPlaneName();
        const auto union_type_name = union_type->controlPlaneName();
        std::vector<unsigned> union_ids;
        union_ids.reserve(stack->getSize());

        for (unsigned index = 0; index < stack->getSize(); ++index) {
            cstring union_name = stack_name + "[" + Util::toString(index) + "]";
            auto fields = new Util::JsonArray();
            for (auto field_info : structure->header_union_fields.at(union_type->getName())) {
                cstring header_name = union_name + "." + field_info.first;
                fields->append(ctxt->json->add_header(field_info.second, header_name));
            }
            union_ids.push_back(ctxt->json->add_union(union_type_name, fields, union_name));
        }

        ctxt->json->add_header_union_stack(union_type_name, stack_name, stack->getSize(),
                                           union_ids);
    }
}

void PortableCodeGenerator::createExterns() {
    /* TODO */
    // add parse_vsets to json
    // add meter_arrays to json
    // add counter_arrays to json
    // add register_arrays to json
    // add checksums to json
    // add learn_list to json
    // add calculations to json
    // add extern_instances to json
}

void PortableCodeGenerator::createActions(ConversionContext *ctxt,
                                          P4::PortableProgramStructure *structure) {
    auto cvt = new ActionConverter(ctxt, true);
    for (auto it : structure->actions) {
        auto action = it.first;
        action->apply(*cvt);
    }
}

void PortableCodeGenerator::createGlobals() {
    /* TODO */
    // for (auto e : globals) {
    //     convertExternInstances(e->node->to<IR::Declaration>(), e->to<IR::ExternBlock>());
    // }
}

cstring PortableCodeGenerator::convertHashAlgorithm(cstring algo) {
    if (algo == "CRC16") {
        return "crc16"_cs;
    }
    if (algo == "CRC16_CUSTOM") {
        return "crc16_custom"_cs;
    }
    if (algo == "CRC32") {
        return "crc32"_cs;
    }
    if (algo == "CRC32_CUSTOM") {
        return "crc32_custom"_cs;
    }
    if (algo == "IDENTITY") {
        return "identity"_cs;
    }
    // BMv2's csum16 is the Internet checksum (RFC 1071)
    if (algo == "ONES_COMPLEMENT16") {
        return "csum16"_cs;
    }
    // Target default chosen to be crc16
    if (algo == "TARGET_DEFAULT") {
        return "crc16"_cs;
    }

    return nullptr;
}

bool PortableRemoveComplexExpressions::storesIgnoredResult(const P4::ExternMethod *method) const {
    // The externs whose results ActionConverter converts. Parsers do not support them.
    static const std::set<cstring> externs = {"DirectMeter"_cs, "Hash"_cs, "Meter"_cs, "Random"_cs,
                                              "Register"_cs};
    if (externs.count(method->originalExternType->name))
        return !isInContext<IR::P4Parser>() &&
               !method->actualMethodType->returnType->is<IR::Type_Void>();
    return P4::RemoveComplexExpressions::storesIgnoredResult(method);
}

ExternConverter_Checksum ExternConverter_Checksum::singleton;
ExternConverter_Counter ExternConverter_Counter::singleton;
ExternConverter_DirectCounter ExternConverter_DirectCounter::singleton;
ExternConverter_Meter ExternConverter_Meter::singleton;
ExternConverter_DirectMeter ExternConverter_DirectMeter::singleton;
ExternConverter_Random ExternConverter_Random::singleton;
ExternConverter_ActionProfile ExternConverter_ActionProfile::singleton;
ExternConverter_ActionSelector ExternConverter_ActionSelector::singleton;
ExternConverter_Digest ExternConverter_Digest::singleton;

Util::IJson *ExternConverter_Checksum::convertExternObject(
    UNUSED ConversionContext *ctxt, UNUSED const P4::ExternMethod *em,
    UNUSED const IR::MethodCallExpression *mc, UNUSED const IR::StatOrDecl *s,
    UNUSED const bool &emitExterns) {
    auto primitive = mkPrimitive("Checksum"_cs);
    return primitive;
}

Util::IJson *ExternConverter_Counter::convertExternObject(UNUSED ConversionContext *ctxt,
                                                          UNUSED const P4::ExternMethod *em,
                                                          UNUSED const IR::MethodCallExpression *mc,
                                                          UNUSED const IR::StatOrDecl *s,
                                                          UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 1) {
        modelError("Expected 1 argument for %1%", mc);
        return nullptr;
    }
    auto primitive = mkPrimitive("_" + em->originalExternType->name + "_" + em->method->name);
    auto parameters = mkParameters(primitive);
    primitive->emplace_non_null("source_info"_cs, s->sourceInfoJsonObj());
    auto ctr = new Util::JsonObject();
    ctr->emplace("type"_cs, "extern");
    ctr->emplace("value"_cs, em->object->controlPlaneName());
    parameters->append(ctr);
    auto index = ctxt->conv->convert(mc->arguments->at(0)->expression);
    parameters->append(index);
    return primitive;
}

Util::IJson *ExternConverter_DirectCounter::convertExternObject(
    UNUSED ConversionContext *ctxt, UNUSED const P4::ExternMethod *em,
    UNUSED const IR::MethodCallExpression *mc, UNUSED const IR::StatOrDecl *s,
    UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 0) {
        modelError("Expected 0 argument for %1%", mc);
        return nullptr;
    }
    // Do not generate any code for this operation
    return nullptr;
}

Util::IJson *ExternConverter_Meter::convertExternObject(UNUSED ConversionContext *ctxt,
                                                        UNUSED const P4::ExternMethod *em,
                                                        UNUSED const IR::MethodCallExpression *mc,
                                                        UNUSED const IR::StatOrDecl *s,
                                                        UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 1 && mc->arguments->size() != 2) {
        modelError("Expected 2 arguments for %1%", mc);
        return nullptr;
    }
    auto primitive = mkPrimitive("_" + em->originalExternType->name + "_" + em->method->name);
    auto parameters = mkParameters(primitive);
    primitive->emplace_non_null("source_info"_cs, s->sourceInfoJsonObj());
    auto mtr = new Util::JsonObject();
    mtr->emplace("type"_cs, "extern");
    mtr->emplace("value"_cs, em->object->controlPlaneName());
    parameters->append(mtr);
    if (mc->arguments->size() == 2) {
        auto result = ctxt->conv->convert(mc->arguments->at(1)->expression);
        parameters->append(result);
    }
    auto index = ctxt->conv->convert(mc->arguments->at(0)->expression);
    parameters->append(index);
    return primitive;
}

Util::IJson *ExternConverter_DirectMeter::convertExternObject(
    UNUSED ConversionContext *ctxt, UNUSED const P4::ExternMethod *em,
    UNUSED const IR::MethodCallExpression *mc, UNUSED const IR::StatOrDecl *s,
    UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 1) {
        modelError("Expected 1 argument for %1%", mc);
        return nullptr;
    }
    auto dest = mc->arguments->at(0);
    ctxt->structure->directMeterMap.setDestination(em->object, dest->expression);
    // Do not generate any code for this operation
    return nullptr;
}

Util::IJson *ExternConverter_Random::convertExternObject(UNUSED ConversionContext *ctxt,
                                                         UNUSED const P4::ExternMethod *em,
                                                         UNUSED const IR::MethodCallExpression *mc,
                                                         UNUSED const IR::StatOrDecl *s,
                                                         UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 1) {
        modelError("Expected 1 argument for %1%", mc);
        return nullptr;
    }
    auto primitive = mkPrimitive("modify_field_rng_uniform"_cs);
    auto params = mkParameters(primitive);
    primitive->emplace_non_null("source_info"_cs, em->method->sourceInfoJsonObj());
    auto dest = ctxt->conv->convert(mc->arguments->at(0)->expression);
    // Get low/high values from the declaration instance
    auto di = em->object->to<IR::Declaration_Instance>();
    auto lo = ctxt->conv->convert(di->arguments->at(0)->expression);
    auto hi = ctxt->conv->convert(di->arguments->at(1)->expression);
    params->append(dest);
    params->append(lo);
    params->append(hi);
    return primitive;
}

Util::IJson *ExternConverter_Digest::convertExternObject(UNUSED ConversionContext *ctxt,
                                                         UNUSED const P4::ExternMethod *em,
                                                         UNUSED const IR::MethodCallExpression *mc,
                                                         UNUSED const IR::StatOrDecl *s,
                                                         UNUSED const bool &emitExterns) {
    if (mc->arguments->size() != 1) {
        modelError("Expected 1 arguments for %1%", mc);
        return nullptr;
    }
    auto primitive = mkPrimitive("generate_digest"_cs);
    auto parameters = mkParameters(primitive);
    primitive->emplace_non_null("source_info"_cs, em->method->sourceInfoJsonObj());
    cstring listName = "digest"_cs;
    // If we are supplied a type argument that is a named type use
    // that for the list name.
    if (mc->typeArguments->size() == 1) {
        auto typeArg = mc->typeArguments->at(0);
        if (typeArg->is<IR::Type_Name>()) {
            auto origType = ctxt->refMap->getDeclaration(typeArg->to<IR::Type_Name>()->path, true);
            if (!origType->is<IR::Type_Struct>()) {
                modelError("%1%: expected a struct type", origType->getNode());
                return nullptr;
            }
            auto st = origType->to<IR::Type_Struct>();
            listName = st->controlPlaneName();
        }
    }
    int id = ctxt->createFieldList(mc->arguments->at(0)->expression, listName, true);
    auto cst = new IR::Constant(id);
    ctxt->typeMap->setType(cst, IR::Type_Bits::get(32));
    auto jcst = ctxt->conv->convert(cst);
    parameters->append(jcst);
    return primitive;
}

void ExternConverter_Checksum::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                     UNUSED const IR::Declaration *c,
                                                     UNUSED const IR::ExternBlock *eb,
                                                     UNUSED const bool &emitExterns) { /* TODO */ }

void ExternConverter_Counter::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                    UNUSED const IR::Declaration *c,
                                                    UNUSED const IR::ExternBlock *eb,
                                                    UNUSED const bool &emitExterns) {
    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();
    auto sz = eb->findParameterValue("n_counters"_cs);
    CHECK_NULL(sz);
    if (!sz->is<IR::Constant>()) {
        modelError("%1%: expected a constant", sz->getNode());
        return;
    }

    // adding counter instance to counter_arrays[]
    auto jctr = new Util::JsonObject();
    jctr->emplace("name"_cs, name);
    jctr->emplace("id"_cs, nextId("counter_arrays"_cs));
    jctr->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());
    jctr->emplace("size"_cs, sz->to<IR::Constant>()->value);
    jctr->emplace("is_direct"_cs, false);
    ctxt->json->counters->append(jctr);

    // add counter instance to extern_instances
    auto extern_obj = new Util::JsonObject();
    extern_obj->emplace("name"_cs, name);
    extern_obj->emplace("id"_cs, nextId("extern_instances"_cs));
    extern_obj->emplace("type"_cs, eb->getName());
    extern_obj->emplace("source_info"_cs, inst->sourceInfoJsonObj());
    ctxt->json->externs->append(extern_obj);
    Util::JsonArray *arr = ctxt->json->insert_array_field(extern_obj, "attribute_values"_cs);

    if (eb->getConstructorParameters()->size() != 2) {
        modelError("%1%: expected two parameters", eb);
        return;
    }
    // first argument to create a counter is just a number, convert and dump to json
    // we get a name from param, type and value from the arguments
    auto attr_obj = new Util::JsonObject();
    auto arg1 = sz->to<IR::Constant>();
    auto param1 = eb->getConstructorParameters()->getParameter(0);
    auto bitwidth = ctxt->typeMap->widthBits(arg1->type, sz->getNode(), false);
    cstring repr = BMV2::stringRepr(arg1->value, ROUNDUP(bitwidth, 8));
    attr_obj->emplace("name"_cs, param1->toString());
    attr_obj->emplace("type"_cs, "hexstr");
    attr_obj->emplace("value"_cs, repr);
    arr->append(attr_obj);

    // second argument is the counter type, this is psa metadata, the converter
    // in conversion context will handle that for us
    auto tp = eb->findParameterValue("type"_cs);
    if (!tp || !tp->is<IR::Declaration_ID>()) {
        modelError("%1%: expected a declaration_id", tp ? tp->getNode() : eb->getNode());
        return;
    }
    auto arg2 = tp->to<IR::Declaration_ID>();
    auto param2 = eb->getConstructorParameters()->getParameter(1);
    auto mem = arg2->toString();
    LOG5("In convertParam with p2 " << param2->toString() << " and mem " << mem);
    auto jsn = ctxt->conv->convertParam(param2, mem);
    arr->append(jsn);
}

void ExternConverter_DirectCounter::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                          UNUSED const IR::Declaration *c,
                                                          UNUSED const IR::ExternBlock *eb,
                                                          UNUSED const bool &emitExterns) {
    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();
    auto it = ctxt->structure->directCounterMap.find(name);
    if (it == ctxt->structure->directCounterMap.end()) {
        ::P4::warning(ErrorType::WARN_UNUSED, "%1%: Direct counter not used; ignoring", inst);
    } else {
        auto jctr = new Util::JsonObject();
        jctr->emplace("name"_cs, name);
        jctr->emplace("id"_cs, nextId("counter_arrays"_cs));
        jctr->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());
        jctr->emplace("is_direct"_cs, true);
        jctr->emplace("binding"_cs, it->second->controlPlaneName());
        ctxt->json->counters->append(jctr);

        // Adding direct counter to EXTERN_INSTANCES

        auto extern_obj = new Util::JsonObject();
        extern_obj->emplace("name"_cs, name);
        extern_obj->emplace("id"_cs, nextId("extern_instances"_cs));
        extern_obj->emplace("type"_cs, eb->getName());
        extern_obj->emplace("source_info"_cs, inst->sourceInfoJsonObj());
        ctxt->json->externs->append(extern_obj);
        Util::JsonArray *arr = ctxt->json->insert_array_field(extern_obj, "attribute_values"_cs);

        // Direct Counter only has a single argument, which is psa metadata
        // converter in conversion context will handle this for us
        auto tp = eb->findParameterValue("type"_cs);
        if (!tp || !tp->is<IR::Declaration_ID>()) {
            modelError("%1%: expected a declaration_id", tp ? tp->getNode() : eb->getNode());
            return;
        }
        if (eb->getConstructorParameters()->size() < 1) {
            modelError("%1%: expected 1 parameter", eb);
            return;
        }
        auto arg = tp->to<IR::Declaration_ID>();
        auto param = eb->getConstructorParameters()->getParameter(0);
        auto mem = arg->toString();
        LOG5("In convertParam with param " << param->toString() << " and mem " << mem);
        auto jsn = ctxt->conv->convertParam(param, mem);
        arr->append(jsn);
    }
}

void ExternConverter_Meter::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                  UNUSED const IR::Declaration *c,
                                                  UNUSED const IR::ExternBlock *eb,
                                                  UNUSED const bool &emitExterns) {
    if (eb->getConstructorParameters()->size() != 2) {
        modelError("%1%: expected two parameters", eb);
        return;
    }

    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();

    // adding meter instance into extern_instances
    auto jext_mtr = new Util::JsonObject();
    jext_mtr->emplace("name"_cs, name);
    jext_mtr->emplace("id"_cs, nextId("extern_instances"_cs));
    jext_mtr->emplace("type"_cs, eb->getName());
    jext_mtr->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());
    ctxt->json->externs->append(jext_mtr);

    // adding attributes to meter extern_instance
    Util::JsonArray *arr = ctxt->json->insert_array_field(jext_mtr, "attribute_values"_cs);

    // is_direct
    auto is_direct = new Util::JsonObject();
    is_direct->emplace("name"_cs, "is_direct");
    is_direct->emplace("type"_cs, "hexstr");
    is_direct->emplace("value"_cs, 0);
    arr->append(is_direct);

    // meter_array size
    auto sz = eb->findParameterValue("n_meters"_cs);
    CHECK_NULL(sz);
    if (!sz->is<IR::Constant>()) {
        modelError("%1%: expected a constant", sz->getNode());
        return;
    }
    auto attr_name = eb->getConstructorParameters()->getParameter(0);
    auto s = sz->to<IR::Constant>();
    auto bitwidth = ctxt->typeMap->widthBits(s->type, sz->getNode(), false);
    cstring val = BMV2::stringRepr(s->value, ROUNDUP(bitwidth, 8));
    auto msz = new Util::JsonObject();
    msz->emplace("name"_cs, attr_name->toString());
    msz->emplace("type"_cs, "hexstr");
    msz->emplace("value"_cs, val);
    arr->append(msz);

    // rate count
    auto rc = new Util::JsonObject();
    rc->emplace("name"_cs, "rate_count");
    rc->emplace("type"_cs, "hexstr");
    rc->emplace("value"_cs, 2);
    arr->append(rc);

    // meter kind
    auto mkind = eb->findParameterValue("type"_cs);
    CHECK_NULL(mkind);
    if (!mkind->is<IR::Declaration_ID>()) {
        modelError("%1%: expected a member", mkind->getNode());
        return;
    }
    cstring mkind_name = mkind->to<IR::Declaration_ID>()->name;
    cstring type;
    if (mkind_name == "PACKETS")
        type = "packets"_cs;
    else if (mkind_name == "BYTES")
        type = "bytes"_cs;
    else
        ::P4::error(ErrorType::ERR_UNEXPECTED, "%1%: unexpected meter type", mkind->getNode());
    auto k = new Util::JsonObject();
    k->emplace("name"_cs, "type");
    k->emplace("type"_cs, "string");
    k->emplace("value"_cs, type);
    arr->append(k);
}

void ExternConverter_DirectMeter::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                        UNUSED const IR::Declaration *c,
                                                        UNUSED const IR::ExternBlock *eb,
                                                        UNUSED const bool &emitExterns) {
    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();
    auto info = ctxt->structure->directMeterMap.getInfo(c);
    if (info == nullptr) return;
    if (info->table == nullptr) {
        ::P4::error(ErrorType::ERR_INVALID,
                    "%1%: direct meter is not associated with any table"
                    " via a direct-meter table property",
                    inst);
        return;
    }
    CHECK_NULL(info->destinationField);

    auto jmtr = new Util::JsonObject();
    jmtr->emplace("name"_cs, name);
    jmtr->emplace("id"_cs, nextId("meter_arrays"_cs));
    jmtr->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());
    jmtr->emplace("is_direct"_cs, true);
    jmtr->emplace("rate_count"_cs, 2);
    auto mkind = eb->findParameterValue("type"_cs);
    CHECK_NULL(mkind);
    if (!mkind->is<IR::Declaration_ID>()) {
        modelError("%1%: expected a member", mkind->getNode());
        return;
    }
    cstring mkind_name = mkind->to<IR::Declaration_ID>()->name;
    cstring type;
    if (mkind_name == "PACKETS") {
        type = "packets"_cs;
    } else if (mkind_name == "BYTES") {
        type = "bytes"_cs;
    } else {
        modelError("%1%: unexpected meter type", mkind->getNode());
        return;
    }
    jmtr->emplace("type"_cs, type);
    jmtr->emplace("size"_cs, info->tableSize);
    cstring tblname = info->table->controlPlaneName();
    jmtr->emplace("binding"_cs, tblname);
    auto result = ctxt->conv->convert(info->destinationField);
    jmtr->emplace("result_target"_cs, result->to<Util::JsonObject>()->get("value"_cs));
    ctxt->json->meter_arrays->append(jmtr);
}

void ExternConverter_Random::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                   UNUSED const IR::Declaration *c,
                                                   UNUSED const IR::ExternBlock *eb,
                                                   UNUSED const bool &emitExterns) { /* TODO */ }

void ExternConverter_ActionProfile::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                          UNUSED const IR::Declaration *c,
                                                          UNUSED const IR::ExternBlock *eb,
                                                          UNUSED const bool &emitExterns) {
    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();
    // Might call this multiple times if the selector/profile is used more than
    // once in a pipeline, so only add it to the action_profiles once
    if (BMV2::JsonObjects::find_object_by_name(ctxt->action_profiles, name)) return;
    auto action_profile = new Util::JsonObject();
    action_profile->emplace("name"_cs, name);
    action_profile->emplace("id"_cs, nextId("action_profiles"_cs));
    action_profile->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());

    auto sz = eb->findParameterValue("size"_cs);
    BUG_CHECK(sz, "%1%Invalid declaration of extern ActionProfile ctor: no size param",
              eb->constructor->srcInfo);

    if (!sz->is<IR::Constant>()) {
        ::P4::error(ErrorType::ERR_EXPECTED, "%1%: expected a constant", sz);
    }
    action_profile->emplace("max_size"_cs, sz->to<IR::Constant>()->value);

    ctxt->action_profiles->append(action_profile);
}

void ExternConverter_ActionSelector::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                           UNUSED const IR::Declaration *c,
                                                           UNUSED const IR::ExternBlock *eb,
                                                           UNUSED const bool &emitExterns) {
    auto inst = c->to<IR::Declaration_Instance>();
    cstring name = inst->controlPlaneName();
    // Might call this multiple times if the selector/profile is used more than
    // once in a pipeline, so only add it to the action_profiles once
    if (BMV2::JsonObjects::find_object_by_name(ctxt->action_profiles, name)) return;
    auto action_profile = new Util::JsonObject();
    action_profile->emplace("name"_cs, name);
    action_profile->emplace("id"_cs, nextId("action_profiles"_cs));
    action_profile->emplace_non_null("source_info"_cs, eb->sourceInfoJsonObj());

    auto sz = eb->findParameterValue("size"_cs);
    BUG_CHECK(sz, "%1%Invalid declaration of extern ActionSelector: no size param",
              eb->constructor->srcInfo);
    if (!sz->is<IR::Constant>()) {
        ::P4::error(ErrorType::ERR_EXPECTED, "%1%: expected a constant", sz);
        return;
    }
    action_profile->emplace("max_size"_cs, sz->to<IR::Constant>()->value);

    auto selector = new Util::JsonObject();
    auto hash = eb->findParameterValue("algo"_cs);

    if (!hash->is<IR::Declaration_ID>()) {
        modelError("%1%: expected a member", hash->getNode());
        return;
    }
    // ExternConverter::convertHashAlgorithm() expects v1model names
    // Convert from PSA/PNA names to v1model names
    PortableCodeGenerator pcg;
    auto v1modelHashName = pcg.convertHashAlgorithm(hash->to<IR::Declaration_ID>()->name);
    if (v1modelHashName.isNullOrEmpty()) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED,
                    "%1%: unsupported hash algorithm for action selector", hash);
        return;
    }
    auto algo = ExternConverter::convertHashAlgorithm(v1modelHashName);
    selector->emplace("algo"_cs, algo);
    auto input = ctxt->get_selector_input(c->to<IR::Declaration_Instance>());
    if (input == nullptr) {
        // the selector is never used by any table, we cannot figure out its
        // input and therefore cannot include it in the JSON
        ::P4::warning(ErrorType::WARN_UNUSED,
                      "Action selector '%1%' is never referenced by a table "
                      "and cannot be included in bmv2 JSON",
                      c);
        return;
    }
    auto j_input = mkArrayField(selector, "input"_cs);
    for (auto expr : *input) ctxt->addToSelectorInput(expr, j_input);
    action_profile->emplace("selector"_cs, selector);

    ctxt->action_profiles->append(action_profile);
}

// For an ActionSelector instantiated in a table property; same mapping as above.
cstring Standard::ActionSelectorTraits<Standard::Arch::PSA>::convertHashAlgorithm(cstring algo) {
    PortableCodeGenerator pcg;
    auto v1modelHashName = pcg.convertHashAlgorithm(algo);
    if (v1modelHashName.isNullOrEmpty()) return cstring::empty;
    return ExternConverter::convertHashAlgorithm(v1modelHashName);
}

cstring Standard::ActionSelectorTraits<Standard::Arch::PNA>::convertHashAlgorithm(cstring algo) {
    return ActionSelectorTraits<Standard::Arch::PSA>::convertHashAlgorithm(algo);
}

void ExternConverter_Digest::convertExternInstance(UNUSED ConversionContext *ctxt,
                                                   UNUSED const IR::Declaration *c,
                                                   UNUSED const IR::ExternBlock *eb,
                                                   UNUSED const bool &emitExterns) { /* TODO */ }

}  // namespace P4::BMV2
