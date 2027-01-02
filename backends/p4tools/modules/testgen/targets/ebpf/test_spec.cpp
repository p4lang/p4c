// SPDX-FileCopyrightText: 2022 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/testgen/targets/ebpf/test_spec.h"

namespace P4::P4Tools::P4Testgen::EBPF {

using namespace P4::literals;

ExternInit::ExternInit(Arguments arguments) : arguments(std::move(arguments)) {}

const ExternInit::Arguments &ExternInit::getArguments() const { return arguments; }

cstring ExternInit::getObjectName() const { return "ExternInit"_cs; }

const ExternInit *ExternInit::evaluate(const Model &model, bool doComplete) const {
    Arguments evaluatedArguments;
    for (const auto &[name, value] : arguments) {
        evaluatedArguments.emplace_back(name, model.evaluate(value, doComplete));
    }
    return new ExternInit(std::move(evaluatedArguments));
}

}  // namespace P4::P4Tools::P4Testgen::EBPF
