// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "helpers.h"

#include "lib/json.h"

namespace P4::BMV2 {

/// constant definition for bmv2
const cstring MatchImplementation::selectorMatchTypeName = "selector"_cs;
const cstring MatchImplementation::rangeMatchTypeName = "range"_cs;
const cstring MatchImplementation::optionalMatchTypeName = "optional"_cs;
const unsigned TableAttributes::defaultTableSize = 1024;
const cstring V1ModelProperties::jsonMetadataParameterName = "standard_metadata"_cs;
const cstring V1ModelProperties::validField = "$valid$"_cs;

Util::IJson *nodeName(const CFG::Node *node) {
    if (node->name.isNullOrEmpty())
        return Util::JsonValue::null;
    else
        return new Util::JsonValue(node->name);
}

Util::JsonArray *mkArrayField(Util::JsonObject *parent, cstring name) {
    auto result = new Util::JsonArray();
    parent->emplace(name, result);
    return result;
}

Util::JsonArray *mkParameters(Util::JsonObject *object) {
    return mkArrayField(object, "parameters"_cs);
}

Util::JsonObject *mkPrimitive(cstring name, Util::JsonArray *appendTo) {
    auto result = new Util::JsonObject();
    result->emplace("op", name);
    appendTo->append(result);
    return result;
}

Util::JsonObject *mkPrimitive(cstring name) {
    auto result = new Util::JsonObject();
    result->emplace("op", name);
    return result;
}

cstring stringRepr(big_int value, unsigned bytes) {
    std::string sign;
    std::stringstream r;
    std::string filler;
    if (value < 0) {
        value = -value;
        sign = "-";
    }
    r << std::hex << value;

    if (bytes > 0) {
        int digits = bytes * 2 - r.str().size();
        BUG_CHECK(digits >= 0, "Cannot represent %1% on %2% bytes", value, bytes);
        filler = std::string(digits, '0');
    }
    return sign + "0x" + filler + r.str();
}

unsigned nextId(cstring group) {
    static std::map<cstring, unsigned> counters;
    return counters[group]++;
}

void ConversionContext::addToFieldList(const IR::Expression *expr, Util::JsonArray *fl) {
    if (auto le = expr->to<IR::ListExpression>()) {
        for (auto e : le->components) {
            addToFieldList(e, fl);
        }
        return;
    } else if (auto si = expr->to<IR::StructExpression>()) {
        for (auto e : si->components) {
            addToFieldList(e->expression, fl);
        }
        return;
    }

    auto type = typeMap->getType(expr, true);
    if (type->is<IR::Type_StructLike>()) {
        // recursively add all fields
        auto st = type->to<IR::Type_StructLike>();
        for (auto f : st->fields) {
            auto member = new IR::Member(expr, f->name);
            typeMap->setType(member, typeMap->getType(f, true));
            addToFieldList(member, fl);
        }
        return;
    }

    bool simple = conv->simpleExpressionsOnly;
    conv->simpleExpressionsOnly = true;  // we do not want casts d2b in field_lists
    auto j = conv->convert(expr);
    conv->simpleExpressionsOnly = simple;  // restore state
    if (auto jo = j->to<Util::JsonObject>()) {
        if (auto t = jo->get("type")) {
            if (auto type = t->to<Util::JsonValue>()) {
                if (*type == "runtime_data") {
                    // Can't have runtime_data in field lists -- need hexstr instead
                    auto val = jo->getAs<Util::JsonValue>("value");
                    j = jo = new Util::JsonObject();
                    jo->emplace("type", "hexstr");
                    jo->emplace("value", stringRepr(val->getIntValue()));
                }
            }
        }
    }
    fl->append(j);
}

void ConversionContext::addToSelectorInput(const IR::Expression *expr, Util::JsonArray *input) {
    auto j = conv->convert(expr);
    auto jo = j->to<Util::JsonObject>();
    auto type = jo ? jo->getAs<Util::JsonValue>("type") : nullptr;
    if (type == nullptr || !(*type == "field")) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: the input of an action selector must be a field on this target", expr);
        return;
    }
    input->append(j);
}

int ConversionContext::createFieldList(const IR::Expression *expr, cstring listName, bool learn) {
    cstring group;
    auto fl = new Util::JsonObject();
    if (learn) {
        group = "learn_lists"_cs;
        json->learn_lists->append(fl);
    } else {
        group = "field_lists"_cs;
        json->field_lists->append(fl);
    }
    int id = nextId(group);
    fl->emplace("id", id);
    fl->emplace("name", listName);
    fl->emplace_non_null("source_info"_cs, expr->sourceInfoJsonObj());
    auto elements = mkArrayField(fl, "elements"_cs);
    addToFieldList(expr, elements);
    return id;
}

void ConversionContext::modelError(const char *format, const IR::Node *node) {
    ::P4::error(format, node);
    ::P4::error("Are you using an up-to-date v1model.p4?");
}

cstring ConversionContext::createCalculation(cstring algo, const IR::Expression *fields,
                                             Util::JsonArray *calculations, bool withPayload,
                                             const IR::Node *sourcePositionNode = nullptr) {
    cstring calcName = refMap->newName("calc_");
    auto calc = new Util::JsonObject();
    calc->emplace("name", calcName);
    calc->emplace("id", nextId("calculations"_cs));
    if (sourcePositionNode != nullptr)
        calc->emplace_non_null("source_info"_cs, sourcePositionNode->sourceInfoJsonObj());
    calc->emplace("algo", algo);
    auto listFields = convertToList(fields, typeMap);
    if (!listFields) {
        modelError("%1%: expected a struct", fields);
        return calcName;
    }
    auto jright = conv->convertWithConstantWidths(listFields);
    if (withPayload) {
        auto array = jright->to<Util::JsonArray>();
        BUG_CHECK(array, "expected a JSON array");
        auto payload = new Util::JsonObject();
        payload->emplace("type", "payload");
        payload->emplace("value", (Util::IJson *)nullptr);
        array->append(payload);
    }
    calc->emplace("input", jright);
    calculations->append(calc);
    return calcName;
}

/// Converts expr into a ListExpression or returns nullptr if not
/// possible
const IR::ListExpression *convertToList(const IR::Expression *expr, P4::TypeMap *typeMap) {
    if (auto l = expr->to<IR::ListExpression>()) return l;

    // expand it into a list
    auto list = new IR::ListExpression({});
    auto type = typeMap->getType(expr, true);
    auto st = type->to<IR::Type_StructLike>();
    if (!st) {
        return nullptr;
    }
    if (auto se = expr->to<IR::StructExpression>()) {
        for (auto f : se->components) list->push_back(f->expression);
    } else {
        for (auto f : st->fields) {
            auto e = new IR::Member(expr, f->name);
            auto ftype = typeMap->getType(f);
            typeMap->setType(e, ftype);
            list->push_back(e);
        }
    }
    typeMap->setType(list, type);
    return list;
}

}  // namespace P4::BMV2
