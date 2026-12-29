// Copyright (C) 2023 Intel Corporation
// SPDX-FileCopyrightText: 2023 Intel Corporation
//
// SPDX-License-Identifier: Apache-2.0

#include "backend.h"
#include "control-plane/p4RuntimeSerializer.h"
#include "frontends/common/applyOptionsPragmas.h"
#include "frontends/common/parseInput.h"
#include "frontends/p4/frontend.h"
#include "ir/ir.h"
#include "lib/error.h"
#include "lib/exceptions.h"
#include "lib/gc.h"
#include "lib/log.h"
#include "lib/nullstream.h"
#include "midend.h"
#include "options.h"
#include "tcAnnotations.h"
#include "version.h"

using namespace P4;

namespace {

class TCFrontEndPolicy : public P4::FrontEndPolicy {
    P4::ParseAnnotations *getParseAnnotations() const override {
        return new TC::ParseTCAnnotations();
    }
};

}  // namespace

int main(int argc, char *const argv[]) {
    setup_gc_logging();
    AutoCompileContext autoTCContext(new TC::TCContext);
    auto &options = TC::TCContext::get().options();
    options.langVersion = TC::TCOptions::FrontendVersion::P4_16;
    options.compilerVersion = version_string();

    if (options.process(argc, argv) != nullptr) {
        options.setInputFile();
    }
    if (::P4::errorCount() > 0) {
        return 1;
    }
    auto hook = options.getDebugHook();
    auto chkprogram = P4::parseP4File(options);
    if (chkprogram == nullptr || ::P4::errorCount() > 0) {
        return 1;
    }

    IR::Ptr<IR::P4Program> program = chkprogram;
    if (program == nullptr || ::P4::errorCount() > 0) {
        return 1;
    }
    try {
        P4::P4COptionPragmaParser optionsPragmaParser(true);
        program->apply(P4::ApplyOptionsPragmas(optionsPragmaParser));
        TCFrontEndPolicy frontEndPolicy;
        P4::FrontEnd frontend(&frontEndPolicy);
        frontend.addDebugHook(hook);
        program = frontend.run(options, program);
    } catch (const Util::P4CExceptionBase &bug) {
        std::cerr << bug.what() << std::endl;
        return 1;
    }
    if (program == nullptr || ::P4::errorCount() > 0) {
        return 1;
    }

    P4::serializeP4RuntimeIfRequired(program, options);

    IR::MutablePtr<IR::ToplevelBlock> toplevel = nullptr;
    TC::MidEnd midEnd;
    midEnd.addDebugHook(hook);
    try {
        toplevel = midEnd.run(options, program);
        if (::P4::errorCount() > 1 || toplevel == nullptr) {
            return 1;
        }
        if (toplevel->getMain() == nullptr) {
            ::P4::error("Cannot process input file. Program does not contain a 'main' module");
            return 1;
        }
        if (!options.dumpJsonFile.empty()) {
            auto dumpJsonStream = openFile(options.dumpJsonFile, true);
            JSONGenerator(*dumpJsonStream).emit(toplevel);
        }
    } catch (const Util::P4CExceptionBase &bug) {
        std::cerr << bug.what() << std::endl;
        return 1;
    }
    if (::P4::errorCount() > 0) {
        return 1;
    }
    TC::Backend backend(toplevel, &midEnd.refMap, &midEnd.typeMap, options);
    if (!backend.process()) return 1;
    std::string progName = backend.tcIR->getPipelineName().string();
    std::string introspecFile = options.outputFolder / (progName + ".json");
    if (auto outIntro = openFile(introspecFile, false)) {
        bool serialized = backend.serializeIntrospectionJson(*outIntro);
        if (!serialized) {
            std::remove(introspecFile.c_str());
            return 1;
        }
    }
    backend.serialize();
    if (::P4::errorCount() > 0) {
        std::remove(introspecFile.c_str());
        return 1;
    }
    return ::P4::errorCount() > 0;
}
