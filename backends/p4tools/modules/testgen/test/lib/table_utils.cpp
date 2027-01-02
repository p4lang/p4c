// SPDX-FileCopyrightText: 2027 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/common/lib/table_utils.h"

#include <gtest/gtest.h>

#include "ir/ir.h"

namespace P4::P4Tools::Test {
namespace {

const IR::Entry *makeLpmEntry(const IR::Expression *key) {
    auto *action = new IR::MethodCallExpression(new IR::PathExpression("NoAction"));
    return new IR::Entry(true, nullptr, new IR::ListExpression({key}), action, false);
}

TEST(TableUtils, LongerLpmPrefixesComeFirst) {
    const auto *type = IR::Type_Bits::get(8);
    const auto *exact = makeLpmEntry(IR::Constant::get(type, 0x12));
    const auto *prefix =
        makeLpmEntry(new IR::Mask(IR::Constant::get(type, 0x10), IR::Constant::get(type, 0xf0)));
    const auto *longerPrefix =
        makeLpmEntry(new IR::Mask(IR::Constant::get(type, 0x10), IR::Constant::get(type, 0xfc)));
    const auto *wildcard = makeLpmEntry(new IR::DefaultExpression());

    EXPECT_TRUE(TableUtils::compareLPMEntries(exact, longerPrefix, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(longerPrefix, exact, 0));
    EXPECT_TRUE(TableUtils::compareLPMEntries(longerPrefix, prefix, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(prefix, longerPrefix, 0));
    EXPECT_TRUE(TableUtils::compareLPMEntries(prefix, wildcard, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(wildcard, prefix, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(wildcard, wildcard, 0));
}

TEST(TableUtils, EqualLpmPrefixLengthsAreEquivalent) {
    const auto *type = IR::Type_Bits::get(8);
    const auto *first = makeLpmEntry(IR::Constant::get(type, 0x11));
    const auto *second = makeLpmEntry(IR::Constant::get(type, 0x12));
    const auto *fullMask =
        makeLpmEntry(new IR::Mask(IR::Constant::get(type, 0x13), IR::Constant::get(type, 0xff)));
    const auto *mask = IR::Constant::get(type, 0xf0);
    const auto *left = makeLpmEntry(new IR::Mask(IR::Constant::get(type, 0x10), mask));
    const auto *right = makeLpmEntry(new IR::Mask(IR::Constant::get(type, 0x20), mask));

    EXPECT_FALSE(TableUtils::compareLPMEntries(left, right, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(right, left, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(first, fullMask, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(fullMask, first, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(first, second, 0));
    EXPECT_FALSE(TableUtils::compareLPMEntries(second, first, 0));
}

}  // namespace
}  // namespace P4::P4Tools::Test
