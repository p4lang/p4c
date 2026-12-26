// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "frontends/common/options.h"
#include "frontends/common/parser_options.h"
#include "lib/error_reporter.h"
#include "lib/fdstream.h"
#include "test/gtest/helpers.h"

namespace P4::Test {

using namespace P4::literals;

namespace {

// Process a single option argument and return the active ErrorReporter instance.
ErrorReporter &processOption(const char *option) {
    auto &options = GTestContext::get().options();
    const char *argv[] = {"test", option};
    options.process(2, const_cast<char *const *>(argv));
    return GTestContext::get().errorReporter();
}

// Retrieve the diagnostic action for a specific option name.
DiagnosticAction actionFor(ErrorReporter &reporter, cstring name) {
    return reporter.getDiagnosticAction(ErrorType::WARN_INVALID, name, DiagnosticAction::Warn);
}

}  // namespace

class DiagnosticOptions : public P4CTest {
 protected:
    // Processing options repoints the process-wide include paths relative to the
    // running binary, not the source tree the standard headers came from, so they
    // stop counting as system files. Restore them for the tests that follow.
    void SetUp() override {
        P4CTest::SetUp();
        savedP4includePath = p4includePath;
#ifdef SUPPORT_P4_14
        savedP4_14includePath = p4_14includePath;
#endif
    }

    void TearDown() override {
        p4includePath = savedP4includePath;
#ifdef SUPPORT_P4_14
        p4_14includePath = savedP4_14includePath;
#endif
        P4CTest::TearDown();
    }

 private:
    std::filesystem::path savedP4includePath;
#ifdef SUPPORT_P4_14
    std::filesystem::path savedP4_14includePath;
#endif
};

TEST_F(DiagnosticOptions, WdisableSingleDiagnostic) {
    auto &reporter = processOption("--Wdisable=some-warning");
    EXPECT_EQ(DiagnosticAction::Ignore, actionFor(reporter, "some-warning"_cs));
}

TEST_F(DiagnosticOptions, WdisableCommaSeparatedDiagnostics) {
    auto &reporter = processOption("--Wdisable=first-warning,second-warning");
    EXPECT_EQ(DiagnosticAction::Ignore, actionFor(reporter, "first-warning"_cs));
    EXPECT_EQ(DiagnosticAction::Ignore, actionFor(reporter, "second-warning"_cs));
}

TEST_F(DiagnosticOptions, WerrorCommaSeparatedDiagnostics) {
    auto &reporter = processOption("--Werror=first-warning,second-warning");
    EXPECT_EQ(DiagnosticAction::Error, actionFor(reporter, "first-warning"_cs));
    EXPECT_EQ(DiagnosticAction::Error, actionFor(reporter, "second-warning"_cs));
}

TEST_F(DiagnosticOptions, WinfoCommaSeparatedDiagnostics) {
    auto &reporter = processOption("--Winfo=first-warning,second-warning");
    EXPECT_EQ(DiagnosticAction::Info, actionFor(reporter, "first-warning"_cs));
    EXPECT_EQ(DiagnosticAction::Info, actionFor(reporter, "second-warning"_cs));
}

TEST_F(DiagnosticOptions, WwarnCommaSeparatedDiagnostics) {
    auto &reporter = processOption("--Wwarn=first-error,second-error");
    EXPECT_EQ(DiagnosticAction::Warn, actionFor(reporter, "first-error"_cs));
    EXPECT_EQ(DiagnosticAction::Warn, actionFor(reporter, "second-error"_cs));
}

TEST_F(DiagnosticOptions, MaxErrorCountRejectsInvalidValues) {
    auto &options = GTestContext::get().options();
    const char *invalid[] = {"abc", "", "-1", "10xyz", "4294967296", "99999999999999999999"};
    for (auto arg : invalid) {
        std::string opt = std::string("--maxErrorCount=") + arg;
        const char *argv[] = {"test", opt.c_str()};
        EXPECT_EQ(nullptr, options.process(2, const_cast<char *const *>(argv))) << "arg: " << arg;
    }
}

TEST_F(DiagnosticOptions, MaxErrorCountAcceptsValidValue) {
    auto &options = GTestContext::get().options();
    const char *argv[] = {"test", "--maxErrorCount=10"};
    EXPECT_NE(nullptr, options.process(2, const_cast<char *const *>(argv)));
    EXPECT_EQ(10u, GTestContext::get().errorReporter().getMaxErrorCount());
}

class PreprocessorOptions : public DiagnosticOptions {};

// Values with spaces, quotes, or `$` must reach the preprocessor unchanged.
TEST_F(PreprocessorOptions, SpecialCharactersArePreserved) {
    const auto dir = std::filesystem::path(::testing::TempDir()) / "p4c it's a $HOME test";
    const auto input = dir / "input file.p4";
    std::filesystem::create_directories(dir / "include dir");
    std::ofstream(dir / "include dir" / "header.p4") << "header_found\n";
    std::ofstream(input) << "#include \"header.p4\"\nSUM STR\n";

    CompilerOptions options;
    const std::string include = "-I" + (dir / "include dir").string();
    const char *argv[] = {"test", include.c_str(), "-DSUM=1 + 1", "-DSTR=\"it's $HOME\"",
                          input.c_str()};
    ASSERT_NE(nullptr, options.process(std::size(argv), const_cast<char *const *>(argv)));
    options.setInputFile();
    auto result = options.preprocess();
    ASSERT_TRUE(result.has_value());
    std::stringstream output;
    FdStream stream(result->get());
    output << stream.rdbuf();
    std::filesystem::remove_all(dir);

    EXPECT_NE(std::string::npos, output.str().find("header_found")) << output.str();
    EXPECT_NE(std::string::npos, output.str().find("1 + 1 \"it's $HOME\"")) << output.str();
}

}  // namespace P4::Test
