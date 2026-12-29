// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "midend.h"

#include "backends/bmv2/common/check_unsupported.h"
#include "backends/bmv2/common/helpers.h"
#include "backends/bmv2/common/v1model.h"
#include "backends/bmv2/psa_switch/options.h"
#include "frontends/common/constantFolding.h"
#include "frontends/common/resolveReferences/resolveReferences.h"
#include "frontends/p4/evaluator/evaluator.h"
#include "frontends/p4/moveDeclarations.h"
#include "frontends/p4/simplify.h"
#include "frontends/p4/simplifyParsers.h"
#include "frontends/p4/strengthReduction.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "frontends/p4/typeMap.h"
#include "frontends/p4/uniqueNames.h"
#include "frontends/p4/unusedDeclarations.h"
#include "midend/actionSynthesis.h"
#include "midend/compileTimeOps.h"
#include "midend/complexComparison.h"
#include "midend/convertEnums.h"
#include "midend/copyStructures.h"
#include "midend/eliminateInvalidHeaders.h"
#include "midend/eliminateNewtype.h"
#include "midend/eliminateSerEnums.h"
#include "midend/eliminateSwitch.h"
#include "midend/eliminateTuples.h"
#include "midend/expandEmit.h"
#include "midend/expandLookahead.h"
#include "midend/fillEnumMap.h"
#include "midend/flattenHeaders.h"
#include "midend/flattenInterfaceStructs.h"
#include "midend/local_copyprop.h"
#include "midend/midEndLast.h"
#include "midend/nestedStructs.h"
#include "midend/noMatch.h"
#include "midend/orderArguments.h"
#include "midend/predication.h"
#include "midend/removeAssertAssume.h"
#include "midend/removeLeftSlices.h"
#include "midend/removeMiss.h"
#include "midend/removeSelectBooleans.h"
#include "midend/removeUnusedParameters.h"
#include "midend/replaceSelectRange.h"
#include "midend/simplifyExternMethod.h"
#include "midend/simplifyKey.h"
#include "midend/simplifySelectCases.h"
#include "midend/simplifySelectList.h"
#include "midend/tableHit.h"
#include "midend/validateProperties.h"

namespace P4::BMV2 {

using namespace P4::literals;

/// This class implements a policy suitable for the ConvertEnums pass.
/// The policy is: convert all enums that are not part of the psa.
/// Use 32-bit values for all enums.
/// Also convert PSA_PacketPath_t to bit<32>
class PsaEnumOn32Bits : public P4::ChooseEnumRepresentation {
    cstring filename;

    bool convert(const IR::Type_Enum *type) const override {
        if (type->name == "PSA_PacketPath_t") return true;
        if (type->name == "PSA_MeterColor_t") return true;
        if (type->srcInfo.isValid()) {
            auto sourceFile = type->srcInfo.getSourceFile();
            if (sourceFile.endsWith(filename))
                // Don't convert any of the standard enums
                return false;
        }
        return true;
    }
    unsigned enumSize(unsigned) const override { return 32; }

 public:
    explicit PsaEnumOn32Bits(cstring filename) : filename(filename) {}
};

/// Checks the actions that a table with an ActionProfile or ActionSelector can
/// run without a member. PSA requires NoAction as the default action of such a
/// table. When a table hits an empty action selector group, BMv2 runs no action,
/// which is what psa_empty_group_action = NoAction() asks for. Reject any other
/// action instead of ignoring it, and psa_empty_group_action on a table without
/// an ActionSelector.
class CheckTableImplementation : public Inspector {
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;

    /// True if the psa_implementation of the table is an extern of this type.
    bool hasImplementation(const IR::P4Table *table, cstring externName) const {
        auto impl = table->properties->getProperty("psa_implementation"_cs);
        if (impl == nullptr) return false;
        auto ev = impl->value->to<IR::ExpressionValue>();
        if (ev == nullptr) return false;
        auto type = typeMap->getType(ev->expression);
        auto et = type != nullptr ? type->to<IR::Type_Extern>() : nullptr;
        return et != nullptr && et->name == externName;
    }

    /// True if the property is NoAction or NoAction().
    bool isNoAction(const IR::Property *property) const {
        auto action = getPropertyAction(property, refMap);
        return action != nullptr && isCoreNoAction(action);
    }

 public:
    CheckTableImplementation(P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : refMap(refMap), typeMap(typeMap) {
        setName("CheckTableImplementation");
    }

    void postorder(const IR::P4Table *table) override {
        bool hasSelector = hasImplementation(table, "ActionSelector"_cs);

        // The frontend adds default_action = NoAction() if it is omitted.
        auto defaultAction =
            table->properties->getProperty(IR::TableProperties::defaultActionPropertyName);
        if ((hasSelector || hasImplementation(table, "ActionProfile"_cs)) &&
            defaultAction != nullptr && !isNoAction(defaultAction)) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "%1%: must be the NoAction of core.p4, because %2% has an ActionProfile or "
                        "ActionSelector",
                        defaultAction, table);
        }

        auto emptyGroupAction = table->properties->getProperty("psa_empty_group_action"_cs);
        if (emptyGroupAction == nullptr) return;
        if (!hasSelector) {
            ::P4::error(ErrorType::ERR_INVALID,
                        "%1%: requires an ActionSelector as psa_implementation", emptyGroupAction);
        } else if (!isNoAction(emptyGroupAction)) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "%1%: only the NoAction of core.p4 is supported on this target, which runs "
                        "no action for an empty action selector group",
                        emptyGroupAction);
        }
    }
};

PsaSwitchMidEnd::PsaSwitchMidEnd(CompilerOptions &options, std::ostream *outStream)
    : PortableMidEnd(options) {
    auto convertEnums = new P4::ConvertEnums(&typeMap, new PsaEnumOn32Bits("psa.p4"_cs));
    auto evaluator = new P4::EvaluatorPass(&refMap, &typeMap);
    auto *strengthReductionPolicy = new P4::StrengthReductionPolicy();
    strengthReductionPolicy->enablePlusSliceToShiftTransform = true;
    P4::LocalCopyPropPolicyCallbackFn policy = [=](const Context *, const IR::Expression *e,
                                                   const DeclarationLookup *refMap) -> bool {
        auto mce = e->to<IR::MethodCallExpression>();
        if (mce == nullptr) return true;
        // FIXME: Add utility method to resolve declaration given a context
        auto mi = P4::MethodInstance::resolve(mce, refMap, &typeMap);
        auto em = mi->to<P4::ExternMethod>();
        if (em == nullptr) return true;
        if (em->originalExternType->name.name == "Register" || em->method->name.name == "read")
            return false;
        if (em->originalExternType->name.name == "Meter" && em->method->name.name == "execute")
            return false;
        return true;
    };
    if (BMV2::PsaSwitchContext::get().options().loadIRFromJson == false) {
        addPasses({
            options.ndebug ? new P4::RemoveAssertAssume(&typeMap) : nullptr,
            new P4::TypeChecking(&refMap, &typeMap),
            new P4::SimplifyExternMethodCalls(&typeMap),
            new P4::TypeChecking(&refMap, &typeMap),
            new CheckUnsupported(&typeMap),
            new CheckTableImplementation(&refMap, &typeMap),
            new P4::RemoveMiss(&typeMap),
            new P4::EliminateNewtype(&typeMap),
            new P4::EliminateInvalidHeaders(&typeMap),
            new P4::EliminateSerEnums(&typeMap),
            convertEnums,
            [this, convertEnums]() { enumMap = convertEnums->getEnumMapping(); },
            new P4::OrderArguments(&typeMap),
            new P4::TypeChecking(&refMap, &typeMap),
            new P4::SimplifyKey(&typeMap,
                                new P4::OrPolicy(new P4::IsValid(&typeMap), new P4::IsMask())),
            new P4::ConstantFolding(&typeMap),
            new P4::StrengthReduction(&typeMap, strengthReductionPolicy),
            new P4::SimplifySelectCases(&typeMap, true),  // require constant keysets
            new P4::ExpandLookahead(&typeMap),
            new P4::ExpandEmit(&typeMap),
            new P4::HandleNoMatch(),
            new P4::SimplifyParsers(),
            new P4::StrengthReduction(&typeMap, strengthReductionPolicy),
            new P4::EliminateTuples(&typeMap),
            new P4::SimplifyComparisons(&typeMap),
            new P4::CopyStructures(&typeMap),
            new P4::NestedStructs(&typeMap),
            new P4::SimplifySelectList(&typeMap),
            new P4::RemoveSelectBooleans(&typeMap),
            new P4::FlattenHeaders(&typeMap, nullptr, true),
            new P4::FlattenInterfaceStructs(&typeMap),
            new P4::ReplaceSelectRange(),
            new P4::Predication(),
            new P4::MoveDeclarations(),  // more may have been introduced
            new P4::ConstantFolding(&typeMap),
            new P4::TypeChecking(&refMap, &typeMap),  // policy below relies on fresh refmap
            new P4::LocalCopyPropagation(&typeMap, nullptr, policy),
            new PassRepeated({
                new P4::ConstantFolding(&typeMap),
                new P4::StrengthReduction(&typeMap, strengthReductionPolicy),
            }),
            new P4::MoveDeclarations(),
            new P4::ValidateTableProperties({
                "psa_implementation"_cs,
                "psa_direct_counter"_cs,
                "psa_direct_meter"_cs,
                "psa_idle_timeout"_cs,
                "psa_empty_group_action"_cs,
                "size"_cs,
            }),
            new P4::SimplifyControlFlow(&typeMap, true),
            new P4::CompileTimeOperations(),
            new P4::TableHit(&typeMap),
            new P4::EliminateSwitch(&typeMap),
            new P4::MoveActionsToTables(&refMap, &typeMap),
            new P4::RemoveLeftSlices(&typeMap),
            new P4::TypeChecking(&refMap, &typeMap),
            new P4::MidEndLast(),
            evaluator,
            [this, evaluator]() { toplevel = evaluator->getToplevelBlock(); },
        });
        if (options.listMidendPasses) {
            listPasses(*outStream, cstring::newline);
            *outStream << std::endl;
            return;
        }
        if (options.excludeMidendPasses) {
            removePasses(options.passesToExcludeMidend);
        }
    } else {
        auto fillEnumMap = new P4::FillEnumMap(new PsaEnumOn32Bits("psa.p4"_cs), &typeMap);
        addPasses({
            new P4::ResolveReferences(&refMap),
            new P4::TypeChecking(&refMap, &typeMap),
            new CheckUnsupported(&typeMap),
            fillEnumMap,
            [this, fillEnumMap]() { enumMap = fillEnumMap->repr; },
            evaluator,
            [this, evaluator]() { toplevel = evaluator->getToplevelBlock(); },
        });
    }
}

}  // namespace P4::BMV2
