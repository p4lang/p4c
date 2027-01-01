/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_BMV2_COMMON_HELPERS_H_
#define BACKENDS_BMV2_COMMON_HELPERS_H_

#include "JsonObjects.h"
#include "backends/bmv2/common/v1model.h"
#include "backends/common/programStructure.h"
#include "controlFlowGraph.h"
#include "expression.h"
#include "frontends/common/model.h"
#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/p4/coreLibrary.h"
#include "ir/ir.h"
#include "lib/cstring.h"
#include "lib/json.h"
#include "lib/ordered_map.h"

namespace P4::BMV2 {

using namespace P4::literals;

#ifndef UNUSED
#define UNUSED __attribute__((__unused__))
#endif

class MatchImplementation {
 public:
    static const cstring selectorMatchTypeName;
    static const cstring rangeMatchTypeName;
    static const cstring optionalMatchTypeName;
};

class TableAttributes {
 public:
    static const unsigned defaultTableSize;
};

class V1ModelProperties {
 public:
    static const cstring jsonMetadataParameterName;

    /// The name of BMV2's valid field. This is a hidden bit<1> field
    /// automatically added by BMV2 to all header types; reading from it tells
    /// you whether the header is valid, just as if you had called isValid().
    static const cstring validField;
};

// V1Model-specific blocks.
enum class BlockConverted {
    None,
    Parser,
    Ingress,
    Egress,
    Deparser,
    ChecksumCompute,
    ChecksumVerify
};

namespace Standard {

/// We re-use as much code as possible between PSA, PNA and v1model. The two
/// architectures have some differences though, in particular regarding naming
/// (of table properties, extern types, parameter names). We define some
/// "traits" for each extern type, templatized by the architecture name (using
/// the Arch enum class defined below), as a convenient way to access
/// architecture-specific names in the unified code.
/// The V1MODEL2020 is the modified v1model.p4 file with a version
/// >= 20200408
enum class Arch { V1MODEL, PSA, PNA, V1MODEL2020 };

/// Traits for the action profile extern, must be specialized for v1model and
/// PSA.
template <Arch arch>
struct ActionProfileTraits;

template <>
struct ActionProfileTraits<Arch::V1MODEL> {
    static const cstring name() { return "action profile"_cs; }
    static const cstring propertyName() {
        return P4V1::V1Model::instance().tableAttributes.tableImplementation.name;
    }
    static const cstring typeName() { return P4V1::V1Model::instance().action_profile.name; }
    static const cstring sizeParamName() { return "size"_cs; }
};

template <>
struct ActionProfileTraits<Arch::V1MODEL2020> : public ActionProfileTraits<Arch::V1MODEL> {};

template <>
struct ActionProfileTraits<Arch::PSA> {
    static const cstring name() { return "action profile"_cs; }
    static const cstring propertyName() { return "psa_implementation"_cs; }
    static const cstring typeName() { return "ActionProfile"_cs; }
    static const cstring sizeParamName() { return "size"_cs; }
};

template <>
struct ActionProfileTraits<Arch::PNA> : public ActionProfileTraits<Arch::PSA> {
    static const cstring propertyName() { return "pna_implementation"_cs; }
};

/// Traits for the action selector extern, must be specialized for v1model and
/// PSA. Inherits from ActionProfileTraits because of their similarities.
template <Arch arch>
struct ActionSelectorTraits;

template <>
struct ActionSelectorTraits<Arch::V1MODEL> : public ActionProfileTraits<Arch::V1MODEL> {
    static const cstring name() { return "action selector"_cs; }
    static const cstring typeName() { return P4V1::V1Model::instance().action_selector.name; }
};

template <>
struct ActionSelectorTraits<Arch::V1MODEL2020> : public ActionProfileTraits<Arch::V1MODEL2020> {};

template <>
struct ActionSelectorTraits<Arch::PSA> : public ActionProfileTraits<Arch::PSA> {
    static const cstring name() { return "action selector"_cs; }
    static const cstring typeName() { return "ActionSelector"_cs; }
    /// Returns the BMv2 name of a PSA_HashAlgorithm_t member, or an empty
    /// string if BMv2 has no such algorithm. Defined in portable_common.
    static cstring convertHashAlgorithm(cstring algo);
};

template <>
struct ActionSelectorTraits<Arch::PNA> : public ActionProfileTraits<Arch::PNA> {
    static const cstring name() { return "action selector"_cs; }
    static const cstring typeName() { return "ActionSelector"_cs; }
    /// Same as for PSA, for a PNA_HashAlgorithm_t member.
    static cstring convertHashAlgorithm(cstring algo);
};

/// Traits for the register extern, must be specialized for v1model and PSA.
template <Arch arch>
struct RegisterTraits;

template <>
struct RegisterTraits<Arch::V1MODEL> {
    static const cstring name() { return "register"_cs; }
    static const cstring typeName() { return P4V1::V1Model::instance().registers.name; }
    static const cstring sizeParamName() { return "size"_cs; }
    /// the index of the type parameter for the data stored in the register, in
    /// the type parameter list of the extern type declaration.
    static size_t dataTypeParamIdx() { return 0; }
    static std::optional<size_t> indexTypeParamIdx() { return std::nullopt; }
};

template <>
struct RegisterTraits<Arch::V1MODEL2020> : public RegisterTraits<Arch::V1MODEL> {
    static std::optional<size_t> indexTypeParamIdx() { return 1; }
};

template <>
struct RegisterTraits<Arch::PSA> {
    static const cstring name() { return "register"_cs; }
    static const cstring typeName() { return "Register"_cs; }
    static const cstring sizeParamName() { return "size"_cs; }
    static size_t dataTypeParamIdx() { return 0; }
    /// the index of the type parameter for the register index, in the type
    /// parameter list of the extern type declaration.
    static std::optional<size_t> indexTypeParamIdx() { return 1; }
};

template <>
struct RegisterTraits<Arch::PNA> : public RegisterTraits<Arch::PSA> {};

/// Names of the PSA and PNA table properties that have no v1model counterpart.
template <Arch arch>
struct TablePropertyTraits;

template <>
struct TablePropertyTraits<Arch::PSA> {
    static const cstring idleTimeout() { return "psa_idle_timeout"_cs; }
};

template <>
struct TablePropertyTraits<Arch::PNA> {
    static const cstring idleTimeout() { return "pna_idle_timeout"_cs; }
};

template <Arch arch>
struct CounterExtern {};
template <Arch arch>
struct MeterExtern {};

}  // namespace Standard

namespace Helpers {

template <typename Kind>
struct CounterlikeTraits;

/// According to the C++11 standard: An explicit specialization shall be declared
/// in a namespace enclosing the specialized template. An explicit specialization
/// whose declarator-id is not qualified shall be declared in the nearest
/// enclosing namespace of the template, or, if the namespace is inline (7.3.1),
/// any namespace from its enclosing namespace set. Such a declaration may also
/// be a definition. If the declaration is not a definition, the specialization
/// may be defined later (7.3.1.2).
///
/// GCC reports an error when trying so specialize CounterlikeTraits<> for
/// Standard::CounterExtern & Standard::MeterExtern outside of the Helpers
/// namespace, even when qualifying CounterlikeTraits<> with Helpers::. It seems
/// to be related to this bug:
/// https://gcc.gnu.org/bugzilla/show_bug.cgi?id=56480.

/// @ref CounterlikeTraits<> specialization for @ref CounterExtern for v1model
template <>
struct CounterlikeTraits<Standard::CounterExtern<Standard::Arch::V1MODEL>> {
    static const cstring name() { return "counter"_cs; }
    static const cstring directPropertyName() {
        return P4V1::V1Model::instance().tableAttributes.counters.name;
    }
    static const cstring typeName() { return P4V1::V1Model::instance().counter.name; }
    static const cstring directTypeName() { return P4V1::V1Model::instance().directCounter.name; }
    static const cstring sizeParamName() { return "size"_cs; }
    static std::optional<size_t> indexTypeParamIdx() { return std::nullopt; }
};

template <>
struct CounterlikeTraits<Standard::CounterExtern<Standard::Arch::V1MODEL2020>> {
    static const cstring name() { return "counter"_cs; }
    static const cstring directPropertyName() {
        return P4V1::V1Model::instance().tableAttributes.counters.name;
    }
    static const cstring typeName() { return P4V1::V1Model::instance().counter.name; }
    static const cstring directTypeName() { return P4V1::V1Model::instance().directCounter.name; }
    static const cstring sizeParamName() { return "size"_cs; }
    static std::optional<size_t> indexTypeParamIdx() { return 0; }
};

/// @ref CounterlikeTraits<> specialization for @ref CounterExtern for PSA
template <>
struct CounterlikeTraits<Standard::CounterExtern<Standard::Arch::PSA>> {
    static const cstring name() { return "counter"_cs; }
    static const cstring directPropertyName() { return "psa_direct_counter"_cs; }
    static const cstring typeName() { return "Counter"_cs; }
    static const cstring directTypeName() { return "DirectCounter"_cs; }
    static const cstring sizeParamName() { return "n_counters"_cs; }
    /// the index of the type parameter for the counter index, in the type
    /// parameter list of the extern type declaration.
    static std::optional<size_t> indexTypeParamIdx() { return 1; }
};

/// @ref CounterlikeTraits<> specialization for @ref CounterExtern for PNA
template <>
struct CounterlikeTraits<Standard::CounterExtern<Standard::Arch::PNA>>
    : public CounterlikeTraits<Standard::CounterExtern<Standard::Arch::PSA>> {
    static const cstring directPropertyName() { return "pna_direct_counter"_cs; }
};

/// @ref CounterlikeTraits<> specialization for @ref MeterExtern for v1model
template <>
struct CounterlikeTraits<Standard::MeterExtern<Standard::Arch::V1MODEL>> {
    static const cstring name() { return "meter"_cs; }
    static const cstring directPropertyName() {
        return P4V1::V1Model::instance().tableAttributes.meters.name;
    }
    static const cstring typeName() { return P4V1::V1Model::instance().meter.name; }
    static const cstring directTypeName() { return P4V1::V1Model::instance().directMeter.name; }
    static const cstring sizeParamName() { return "size"_cs; }
    static std::optional<size_t> indexTypeParamIdx() { return std::nullopt; }
};

template <>
struct CounterlikeTraits<Standard::MeterExtern<Standard::Arch::V1MODEL2020>> {
    static const cstring name() { return "meter"_cs; }
    static const cstring directPropertyName() {
        return P4V1::V1Model::instance().tableAttributes.meters.name;
    }
    static const cstring typeName() { return P4V1::V1Model::instance().meter.name; }
    static const cstring directTypeName() { return P4V1::V1Model::instance().directMeter.name; }
    static const cstring sizeParamName() { return "size"_cs; }
    static std::optional<size_t> indexTypeParamIdx() { return 0; }
};

/// @ref CounterlikeTraits<> specialization for @ref MeterExtern for PSA
template <>
struct CounterlikeTraits<Standard::MeterExtern<Standard::Arch::PSA>> {
    static const cstring name() { return "meter"_cs; }
    static const cstring directPropertyName() { return "psa_direct_meter"_cs; }
    static const cstring typeName() { return "Meter"_cs; }
    static const cstring directTypeName() { return "DirectMeter"_cs; }
    static const cstring sizeParamName() { return "n_meters"_cs; }
    /// the index of the type parameter for the meter index, in the type
    /// parameter list of the extern type declaration.
    static std::optional<size_t> indexTypeParamIdx() { return 0; }
};

/// @ref CounterlikeTraits<> specialization for @ref MeterExtern for PNA
template <>
struct CounterlikeTraits<Standard::MeterExtern<Standard::Arch::PNA>>
    : public CounterlikeTraits<Standard::MeterExtern<Standard::Arch::PSA>> {
    static const cstring directPropertyName() { return "pna_direct_meter"_cs; }
};

}  // namespace Helpers

using BlockTypeMap = std::map<const IR::Block *, const IR::Type *>;

/// XXX(hanw): This convenience class stores pointers to the data structures
/// that are commonly used during the program translation. Due to the limitation
/// of current IR structure, these data structure are only refreshed by the
/// evaluator pass. In the long term, integrating these data structures as part
/// of the IR tree would simplify this kind of bookkeeping effort.
using SelectorInput = std::vector<const IR::Expression *>;

struct ConversionContext {
    /// context
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;
    const IR::ToplevelBlock *toplevel;
    /// Block currently being converted.
    BlockConverted blockConverted;
    /// ProgramStructure pointer.
    P4::ProgramStructure *structure;
    /// Expression converter is used in many places.
    ExpressionConverter *conv;
    /// Final json output.
    BMV2::JsonObjects *json;

    /// For action profile conversion.
    Util::JsonArray *action_profiles = nullptr;

    std::map<const IR::Declaration_Instance *, SelectorInput> selector_input_map;

    const SelectorInput *get_selector_input(const IR::Declaration_Instance *selector) {
        auto it = selector_input_map.find(selector);
        if (it == selector_input_map.end()) return nullptr;  // selector never used
        return &it->second;
    }

    ConversionContext(P4::ReferenceMap *refMap, P4::TypeMap *typeMap,
                      const IR::ToplevelBlock *toplevel, P4::ProgramStructure *structure,
                      ExpressionConverter *conv, JsonObjects *json)
        : refMap(refMap),
          typeMap(typeMap),
          toplevel(toplevel),
          blockConverted(BlockConverted::None),
          structure(structure),
          conv(conv),
          json(json) {}

    void addToFieldList(const IR::Expression *expr, Util::JsonArray *fl);
    /// Converts @p expr and appends it to @p input, the input of an action selector.
    /// BMv2 only accepts fields there, so anything else is an error.
    void addToSelectorInput(const IR::Expression *expr, Util::JsonArray *input);
    int createFieldList(const IR::Expression *expr, cstring listName, bool learn = false);
    cstring createCalculation(cstring algo, const IR::Expression *fields,
                              Util::JsonArray *calculations, bool usePayload, const IR::Node *node);
    static void modelError(const char *format, const IR::Node *place);
};

/// The action that an action-valued table property, such as default_action,
/// names: `a` or `a(args)`; nullptr otherwise.
inline const IR::P4Action *getPropertyAction(const IR::Property *property,
                                             const P4::ReferenceMap *refMap) {
    auto ev = property->value->to<IR::ExpressionValue>();
    if (ev == nullptr) return nullptr;
    auto expr = ev->expression;
    if (auto mce = expr->to<IR::MethodCallExpression>()) expr = mce->method;
    auto pe = expr->to<IR::PathExpression>();
    if (pe == nullptr) return nullptr;
    auto decl = refMap->getDeclaration(pe->path);
    return decl != nullptr ? decl->to<IR::P4Action>() : nullptr;
}

/// True for the NoAction of core.p4. The frontend copies it into each control
/// under the control-plane name "NoAction"; a NoAction declared in a control
/// has the name of the control as a prefix. An empty action annotated with
/// @name(".NoAction") is accepted as well: it behaves like NoAction.
inline bool isCoreNoAction(const IR::P4Action *action) {
    return action->controlPlaneName() == P4::P4CoreLibrary::instance().noAction.name &&
           action->parameters->empty() && action->body->empty();
}

Util::IJson *nodeName(const CFG::Node *node);
Util::JsonArray *mkArrayField(Util::JsonObject *parent, cstring name);
Util::JsonArray *mkParameters(Util::JsonObject *object);
Util::JsonObject *mkPrimitive(cstring name, Util::JsonArray *appendTo);
Util::JsonObject *mkPrimitive(cstring name);
cstring stringRepr(big_int value, unsigned bytes = 0);
unsigned nextId(cstring group);
/// Converts expr into a ListExpression or returns nullptr if not possible
const IR::ListExpression *convertToList(const IR::Expression *expr, P4::TypeMap *typeMap);

}  // namespace P4::BMV2

#endif /* BACKENDS_BMV2_COMMON_HELPERS_H_ */
