// SPDX-FileCopyrightText: 2024 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/smith/core/target.h"

#include <memory>
#include <string>

#include "backends/p4tools/common/compiler/compiler_target.h"
#include "backends/p4tools/common/compiler/context.h"
#include "backends/p4tools/common/core/target.h"
#include "backends/p4tools/modules/smith/options.h"

namespace P4::P4Tools::P4Smith {

SmithTarget::SmithTarget(const std::string &deviceName, const std::string &archName)
    : P4Tools::CompilerTarget("smith", deviceName, archName) {}

std::unique_ptr<ICompileContext> SmithTarget::makeContext() const {
    return std::make_unique<P4Tools::CompileContext<SmithOptions>>();
}

const SmithTarget &SmithTarget::get() { return P4Tools::Target::get<SmithTarget>("smith"); }

}  // namespace P4::P4Tools::P4Smith
