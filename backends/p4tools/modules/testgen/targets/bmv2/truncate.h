/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_BMV2_TRUNCATE_H_
#define BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_BMV2_TRUNCATE_H_

#include "ir/ir.h"
#include "lib/big_int_util.h"

#include "backends/p4tools/modules/testgen/lib/execution_state.h"

/// Helpers to model the v1model truncate extern. The limit is stored in the execution state until
/// the packet leaves the switch.
namespace P4::P4Tools::P4Testgen::Bmv2::Truncate {

/// @returns the current limit in bytes. This is the largest possible value if the program did not
/// call truncate, and a taint expression if the limit is not predictable.
const IR::Expression *getLimit(const ExecutionState &state);

/// Apply a call to truncate with the given @param length to @param state. The smallest length wins.
/// The limit becomes unknown if the length, or whether the call is executed, is not predictable.
void addLimit(ExecutionState &state, const IR::Expression *length);

/// Forget all earlier calls to truncate. Used when the switch creates a new packet.
void clearLimit(ExecutionState &state);

/// @returns true if @param limit, as returned by getLimit, is not predictable.
bool isUnknown(const IR::Expression *limit);

/// @returns the first @param limitBytes bytes of @param data. Shorter data is not padded.
const IR::Constant *takePrefix(const IR::Constant *data, const big_int &limitBytes);

}  // namespace P4::P4Tools::P4Testgen::Bmv2::Truncate

#endif /* BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_BMV2_TRUNCATE_H_ */
