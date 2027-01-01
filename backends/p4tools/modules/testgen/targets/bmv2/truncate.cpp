// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/testgen/targets/bmv2/truncate.h"

#include "backends/p4tools/common/lib/taint.h"
#include "backends/p4tools/common/lib/variables.h"
#include "ir/irutils.h"
#include "ir/visitor.h"
#include "lib/cstring.h"

namespace P4::P4Tools::P4Testgen::Bmv2::Truncate {

using namespace P4::literals;

/// @returns true if the value of @param length is not known when the test is generated.
static bool isUnpredictable(const IR::Expression *length) {
    bool unpredictable = Taint::hasTaint(length);
    // Concolic values, such as hashes, are only resolved for the packet, the output port, and the
    // path constraints.
    forAllMatching<IR::ConcolicVariable>(
        length, [&unpredictable](const IR::ConcolicVariable *) { unpredictable = true; });
    return unpredictable;
}

const IR::Expression *getLimit(const ExecutionState &state) {
    if (state.hasProperty("truncate_length"_cs)) {
        return state.getProperty<const IR::Expression *>("truncate_length"_cs);
    }
    return IR::getMaxValueConstant(IR::Type_Bits::get(32));
}

void addLimit(ExecutionState &state, const IR::Expression *length) {
    const auto *limit = getLimit(state);
    if (isUnknown(limit)) {
        return;
    }
    if (state.getProperty<bool>("inUndefinedState"_cs) || isUnpredictable(length)) {
        limit = ToolsVariables::getTaintExpression(length->type);
    } else if (state.hasProperty("truncate_length"_cs)) {
        // The lengths may be symbolic, so the solver has to compare them.
        limit = new IR::Mux(length->type, new IR::Lss(limit, length), limit, length);
    } else {
        limit = length;
    }
    state.setProperty("truncate_length"_cs, limit);
}

void clearLimit(ExecutionState &state) { state.deleteProperty("truncate_length"_cs); }

bool isUnknown(const IR::Expression *limit) { return limit->is<IR::TaintExpression>(); }

const IR::Constant *takePrefix(const IR::Constant *data, const big_int &limitBytes) {
    int width = data->type->width_bits();
    // The limit may not fit into an int once converted to bits.
    big_int limitBits = limitBytes * 8;
    if (limitBits >= width) {
        return data;
    }
    int keep = static_cast<int>(limitBits);
    return IR::Constant::get(IR::Type_Bits::get(keep), data->value >> (width - keep));
}

}  // namespace P4::P4Tools::P4Testgen::Bmv2::Truncate
