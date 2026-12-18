/*
 * SPDX-FileCopyrightText: 2026 SammyRyuga
 * SPDX-License-Identifier: Apache-2.0
 */

#include <unistd.h>

#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <string>

namespace P4::TC {
namespace {

struct InvalidAnnotation {
    const char *name;
    const char *definition;
};

class StructuredTCTypeDeathTest : public ::testing::TestWithParam<InvalidAnnotation> {};

TEST_P(StructuredTCTypeDeathTest, ReportsSourceDiagnostic) {
    auto output = (std::filesystem::path(::testing::TempDir()) / "p4tc-XXXXXX").string();
    ASSERT_NE(mkdtemp(output.data()), nullptr);

    // exec preserves the compiler's exit status and signals for GoogleTest.
    EXPECT_EXIT(execl("./p4c-pna-p4tc", "p4c-pna-p4tc", "-D", GetParam().definition, "-o",
                      output.c_str(), P4TC_TEST_PROGRAM, static_cast<char *>(nullptr)),
                ::testing::ExitedWithCode(1),
                ::testing::AllOf(::testing::ContainsRegex(
                                     R"(structured_tc_type_annotations\.p4\([0-9]+\):.*)"
                                     "error: @tc_type: expected exactly one string argument"),
                                 ::testing::Not(::testing::HasSubstr("Compiler Bug"))));

    std::filesystem::remove_all(output);
}

INSTANTIATE_TEST_SUITE_P(
    InvalidBody, StructuredTCTypeDeathTest,
    ::testing::Values(InvalidAnnotation{"EmptyField", "EMPTY_BODY"},
                      InvalidAnnotation{"KeyValueKey", "KEY_VALUE_BODY"},
                      InvalidAnnotation{"NumericParameter", "NON_STRING_BODY=1"},
                      InvalidAnnotation{"BooleanParameter", "NON_STRING_BODY=true"},
                      InvalidAnnotation{"ExtraParameterArgument", "EXTRA_ARGUMENT"}),
    [](const ::testing::TestParamInfo<InvalidAnnotation> &info) { return info.param.name; });

}  // namespace
}  // namespace P4::TC
