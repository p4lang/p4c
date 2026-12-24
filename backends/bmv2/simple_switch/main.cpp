// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

#include "backends/bmv2/common/JsonObjects.h"
#include "backends/bmv2/simple_switch/midend.h"
#include "backends/bmv2/simple_switch/options.h"
#include "backends/bmv2/simple_switch/simpleSwitch.h"
#include "backends/bmv2/simple_switch/version.h"
#include "control-plane/p4RuntimeSerializer.h"
#include "frontends/common/applyOptionsPragmas.h"
#include "frontends/common/parseInput.h"
#include "frontends/p4/frontend.h"
#include "frontends/p4/strengthReduction.h"
#include "ir/ir.h"
#include "ir/json_generator.h"
#include "ir/json_loader.h"
#include "lib/algorithm.h"
#include "lib/crash.h"
#include "lib/error.h"
#include "lib/exceptions.h"
#include "lib/gc.h"
#include "lib/log.h"
#include "lib/nullstream.h"

using namespace P4;

namespace {

class Bmv2FrontEndPolicy : public P4::FrontEndPolicy {
 public:
    P4::StrengthReductionPolicy *getStrengthReductionPolicy() const override {
        auto *policy = new P4::StrengthReductionPolicy();
        policy->enablePlusSliceToShiftTransform = true;
        return policy;
    }
};

}  // namespace

int main(int argc, char *const argv[]) {
    setup_gc_logging();
    setup_signals();

    BMV2::SimpleSwitchContext simpleSwitchContext;
    AutoCompileContext driverContextGuard(&simpleSwitchContext);
    auto &options = simpleSwitchContext.options();
    options.langVersion = CompilerOptions::FrontendVersion::P4_16;
    options.compilerVersion = cstring(BMV2_SIMPLESWITCH_VERSION_STRING);

    if (options.process(argc, argv) != nullptr) {
        if (options.loadIRFromJson == false) options.setInputFile();
    }
    if (::P4::errorCount() > 0) return 1;

    auto hook = options.getDebugHook();

    // BMV2 is required for compatibility with the previous compiler.
    options.preprocessor_options += " -D__TARGET_BMV2__";

    IR::Ptr<IR::P4Program> program = nullptr;
    IR::Ptr<IR::ToplevelBlock> toplevel = nullptr;

    if (options.loadIRFromJson == false) {
        program = P4::parseP4File(options);

        if (::P4::errorCount() > 0) return 1;
        if (program == nullptr) return options.doNotCompile ? 0 : 1;
        try {
            P4::P4COptionPragmaParser optionsPragmaParser(true);
            program->apply(P4::ApplyOptionsPragmas(optionsPragmaParser));

            Bmv2FrontEndPolicy fePolicy;
            P4::FrontEnd frontend(&fePolicy);
            frontend.addDebugHook(hook);
            program = frontend.run(options, program);
        } catch (const std::exception &bug) {
            std::cerr << bug.what() << std::endl;
            return 1;
        }
        if (program == nullptr || ::P4::errorCount() > 0) return 1;
    } else {
        std::filebuf fb;
        if (fb.open(options.file, std::ios::in) == nullptr) {
            ::P4::error(ErrorType::ERR_IO, "%s: No such file or directory.", options.file);
            return 1;
        }
        std::istream inJson(&fb);
        JSONLoader jsonFileLoader(inJson);
        if (!jsonFileLoader) {
            ::P4::error(ErrorType::ERR_IO, "%s: Not valid json input file", options.file);
            return 1;
        }
        program = new IR::P4Program(jsonFileLoader);
        fb.close();
    }

    P4::serializeP4RuntimeIfRequired(program, options);
    if (::P4::errorCount() > 0) return 1;

    BMV2::SimpleSwitchMidEnd midEnd(options);
    midEnd.addDebugHook(hook);
    try {
        toplevel = midEnd.process(program);
        if (::P4::errorCount() > 1 || toplevel == nullptr || toplevel->getMain() == nullptr)
            return 1;
        if (!options.dumpJsonFile.empty() && !options.loadIRFromJson) {
            auto dumpJsonStream = openFile(options.dumpJsonFile, true);
            JSONGenerator(*dumpJsonStream, true).emit(program);
        }
    } catch (const std::exception &bug) {
        std::cerr << bug.what() << std::endl;
        return 1;
    }
    if (::P4::errorCount() > 0) return 1;

    BMV2::SimpleSwitchBackend backend(options, &midEnd.refMap, &midEnd.typeMap, &midEnd.enumMap);

    // Necessary because BMV2Context is expected at the top of stack in further processing
    BMV2::BMV2Context backendContext(simpleSwitchContext);
    AutoCompileContext backendContextGuard(&backendContext);
    try {
        backend.convert(toplevel);
    } catch (const std::exception &bug) {
        std::cerr << bug.what() << std::endl;
        return 1;
    }
    if (::P4::errorCount() > 0) return 1;

    if (!options.outputFile.empty()) {
        if (auto out = openFile(options.outputFile, false)) {
            backend.serialize(*out);
            out->flush();
        }
    }

    return ::P4::errorCount() > 0;
}
