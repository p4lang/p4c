// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include "bf_gtest_helpers.h"
#include "gtest/gtest.h"
#include "test/gtest/env.h"

namespace P4::Test {

TEST(P4v14StatefulAlu, RegisterInitializer) {
    TestCode test(std::filesystem::path(sourcePath) /
                  "testdata/tofino/p4-14-register-initializer.p4");
    ASSERT_TRUE(test.CreateBackend());
    ASSERT_TRUE(test.apply_pass(TestCode::Pass::FullBackend));
    auto result =
        test.match(TestCode::CodeBlock::MauAsm, {"`.*`", "initial_value: { lo: 17 , hi: 42 }"});
    EXPECT_TRUE(result.success) << test.extract_code(TestCode::CodeBlock::MauAsm);
}

TEST(P4v14StatefulAlu, SignedPredicateComparesFullSum) {
    TestCode test(std::filesystem::path(sourcePath) /
                  "testdata/p4_16_samples/tofino/p4-14-signed-salu-predicate.p4");
    ASSERT_TRUE(test.CreateBackend());
    ASSERT_TRUE(test.apply_pass(TestCode::Pass::FullBackend));
    // For INT32_MIN + (-1) < 0, lss.s sees a negative sum. With lss.uus,
    // the sum wraps to INT32_MAX and the same condition is false.
    auto result = test.match(TestCode::CodeBlock::MauAsm, {"`.*`", "- lss.s "});
    EXPECT_TRUE(result.success) << test.extract_code(TestCode::CodeBlock::MauAsm);
}

}  // namespace P4::Test
