// Copyright (C) 2023 Intel Corporation
// SPDX-FileCopyrightText: 2023 Intel Corporation
//
// SPDX-License-Identifier: Apache-2.0

#include "midend.h"

namespace P4::TC {

IR::MutablePtr<IR::ToplevelBlock> MidEnd::run(TCOptions &options, IR::Ptr<IR::P4Program> program,
                                              std::ostream *outStream) {
    if (program == nullptr && options.listMidendPasses == 0) return nullptr;
    auto evaluator = new P4::EvaluatorPass(&refMap, &typeMap);

    PassManager midEnd = {};
    midEnd.addPasses({
        new P4::ConvertEnums(&typeMap, new P4::EnumOn32Bits()),
        new P4::OrderArguments(&typeMap),
        new P4::ClearTypeMap(&typeMap),
        new P4::RemoveMiss(&typeMap),
        new P4::EliminateInvalidHeaders(&typeMap),
        new P4::EliminateNewtype(&typeMap),
        new P4::EliminateSerEnums(&typeMap),
        new P4::SimplifyControlFlow(&typeMap, true),
        new P4::SimplifyKey(&typeMap,
                            new P4::OrPolicy(new P4::IsValid(&typeMap), new P4::IsLikeLeftValue())),
        new P4::RemoveExits(&typeMap),
        new P4::ConstantFolding(&typeMap),
        new P4::SimplifySelectCases(&typeMap, false),  // accept non-constant keysets
        new P4::ExpandEmit(&typeMap),
        new P4::HandleNoMatch(),
        new P4::SimplifyParsers(),
        new PassRepeated({
            new P4::ConstantFolding(&typeMap),
            new P4::StrengthReduction(&typeMap),
        }),
        new P4::SimplifyComparisons(&typeMap),
        new P4::EliminateTuples(&typeMap),
        new P4::SimplifySelectList(&typeMap),
        new P4::MoveDeclarations(),  // more may have been introduced
        new P4::LocalCopyPropagation(&typeMap),
        new PassRepeated({
            new P4::ConstantFolding(&typeMap),
            new P4::StrengthReduction(&typeMap),
        }),
        new P4::RemoveSelectBooleans(&typeMap),
        new P4::SingleArgumentSelect(&typeMap),
        new P4::ConstantFolding(&typeMap),
        new P4::SimplifyControlFlow(&typeMap, true),
        new P4::TableHit(&typeMap),
        new P4::RemoveLeftSlices(&typeMap),
        new EBPF::Lower(&refMap, &typeMap, std::nullopt),
        new P4::ParsersUnroll({true, true}, &refMap, &typeMap),
        evaluator,
        new P4::MidEndLast(),
    });
    if (options.listMidendPasses) {
        midEnd.listPasses(*outStream, cstring::newline);
        *outStream << std::endl;
    }
    midEnd.setName("MidEnd");
    midEnd.addDebugHooks(hooks);
    program = program->apply(midEnd);
    if (::P4::errorCount() > 0) return nullptr;

    return evaluator->getToplevelBlock();
}

}  // namespace P4::TC
