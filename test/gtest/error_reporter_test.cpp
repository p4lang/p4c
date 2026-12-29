// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "lib/error_reporter.h"

#include <gtest/gtest.h>

#include <optional>
#include <sstream>
#include <vector>

namespace P4::Test {
namespace {

struct Located {
    Util::SourceInfo source;
    Util::SourceInfo getSourceInfo() const { return source; }
};

std::ostream &operator<<(std::ostream &out, const Located &) { return out << "value"; }

}  // namespace

TEST(ErrorReporter, ErrorReporterDispatch) {
    struct RecordingReporter : ErrorReporter {
        std::vector<std::optional<int>> codes;
        std::vector<unsigned> errorCountsAtEmission;
        unsigned parserMessages = 0;

        void emit_message(const ErrorMessage &msg) override {
            codes.push_back(msg.diagnosticCode);
            errorCountsAtEmission.push_back(getErrorCount());
            ErrorReporter::emit_message(msg);
        }
        void emit_message(const ParserErrorMessage &msg) override {
            ++parserMessages;
            errorCountsAtEmission.push_back(getErrorCount());
            ErrorReporter::emit_message(msg);
        }
    } reporter;

    std::ostringstream output;
    reporter.setOutputStream(&output);
    // These two catalog entries share a name, but retain their distinct codes.
    reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_EXPRESSION, "first", "");
    reporter.diagnose(DiagnosticAction::Error, ErrorType::ERR_EXPRESSION, "second", "");
    ASSERT_EQ(2u, reporter.codes.size());
    EXPECT_EQ(ErrorType::WARN_EXPRESSION, reporter.codes[0]);
    EXPECT_EQ(ErrorType::ERR_EXPRESSION, reporter.codes[1]);
    EXPECT_EQ("[--Wwarn=expr] warning: first\n[--Werror=expr] error: second\n", output.str());
    EXPECT_EQ(1u, reporter.getWarningCount());
    EXPECT_EQ(1u, reporter.getErrorCount());

    reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "suppressed", "");
    EXPECT_EQ(2u, reporter.codes.size());
    EXPECT_EQ(2u, reporter.getDiagnosticCount());

    // Parser diagnostics still use their own virtual hook and do not enforce the error limit.
    reporter.setMaxErrorCount(1);
    reporter.parser_error(Util::SourceInfo{}, "syntax error");
    Util::InputSources sources;
    sources.appendText("x");
    reporter.parser_error(&sources, "%s", "syntax error");
    EXPECT_EQ(2u, reporter.parserMessages);
    EXPECT_EQ(3u, reporter.getErrorCount());
    EXPECT_EQ((std::vector<unsigned>{0, 1, 2, 3}), reporter.errorCountsAtEmission);
    EXPECT_NE(std::string::npos, output.str().find(":syntax error\n"));
}

TEST(ErrorReporter, ErrorReporterPolicyAndLimit) {
    struct RecordingReporter : ErrorReporter {
        std::vector<std::optional<int>> codes;
        std::vector<ErrorMessage::MessageType> types;
        void emit_message(const ErrorMessage &msg) override {
            codes.push_back(msg.diagnosticCode);
            types.push_back(msg.type);
        }
    } reporter;

    reporter.setDiagnosticAction("failed", DiagnosticAction::Ignore);
    reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "ignored", "");
    EXPECT_TRUE(reporter.codes.empty());

    Util::InputSources sources;
    sources.appendText("value");
    Located node{Util::SourceInfo(&sources, Util::SourcePosition(1, 0))};
    reporter.setDiagnosticAction("failed", DiagnosticAction::Warn);
    reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "%1%", "", &node);
    reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "%1%", "", &node);
    ASSERT_EQ(1u, reporter.codes.size());
    EXPECT_EQ(1u, reporter.getWarningCount());

    reporter.setDiagnosticAction("failed", DiagnosticAction::Error);
    reporter.setMaxErrorCount(1);
    EXPECT_THROW(reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "promoted", ""),
                 Util::CompilationError);
    ASSERT_EQ(2u, reporter.codes.size());
    EXPECT_EQ(ErrorMessage::MessageType::Error, reporter.types[1]);
    EXPECT_EQ(ErrorType::WARN_FAILED, reporter.codes[1]);
    EXPECT_EQ(1u, reporter.getErrorCount());
}

TEST(ErrorReporter, ErrorReporterCountsBeforeFormatting) {
    struct RecordingReporter : ErrorReporter {
        unsigned emitted = 0;
        void emit_message(const ErrorMessage &) override { ++emitted; }
    } reporter;

    // A missing format argument throws, but the diagnostic has already been counted.
    EXPECT_THROW(reporter.diagnose(DiagnosticAction::Info, nullptr, "%1%", ""), Util::CompilerBug);
    EXPECT_EQ(1u, reporter.getInfoCount());
    EXPECT_THROW(reporter.diagnose(DiagnosticAction::Warn, ErrorType::WARN_FAILED, "%1%", ""),
                 Util::CompilerBug);
    EXPECT_EQ(1u, reporter.getWarningCount());

    reporter.setMaxErrorCount(1);
    EXPECT_THROW(reporter.diagnose(DiagnosticAction::Error, ErrorType::ERR_EXPECTED, "%1%", ""),
                 Util::CompilerBug);
    EXPECT_EQ(1u, reporter.getErrorCount());
    EXPECT_EQ(0u, reporter.emitted);

    Util::InputSources sources;
    sources.appendText("x");
    EXPECT_THROW(reporter.parser_error(&sources, "%d", "invalid"), Util::CompilerBug);
    EXPECT_EQ(2u, reporter.getErrorCount());
}

TEST(ErrorReporter, ErrorReporterUnknownNumericPolicy) {
    struct RecordingReporter : ErrorReporter {
        std::vector<std::optional<int>> codes;
        void emit_message(const ErrorMessage &msg) override {
            codes.push_back(msg.diagnosticCode);
            ErrorReporter::emit_message(msg);
        }
    } reporter;
    std::ostringstream output;
    reporter.setOutputStream(&output);

    reporter.setDefaultWarningDiagnosticAction(DiagnosticAction::Error);
    reporter.diagnose(DiagnosticAction::Warn, -1, "unknown", "");
    ASSERT_EQ(1u, reporter.codes.size());
    EXPECT_EQ(-1, reporter.codes[0]);
    EXPECT_EQ("[--Werror=--unknown--] error: unknown\n", output.str());
    EXPECT_EQ(1u, reporter.getErrorCount());

    RecordingReporter filtered;
    std::ostringstream filteredOutput;
    filtered.setOutputStream(&filteredOutput);
    filtered.setDiagnosticAction("--unknown--", DiagnosticAction::Ignore);
    filtered.diagnose(DiagnosticAction::Warn, 9999, "ignored", "");
    EXPECT_TRUE(filtered.codes.empty());
    EXPECT_EQ(0u, filtered.getDiagnosticCount());
    EXPECT_TRUE(filteredOutput.str().empty());

    RecordingReporter named;
    std::ostringstream namedOutput;
    named.setOutputStream(&namedOutput);
    named.diagnose(DiagnosticAction::Info, nullptr, "named", "");
    ASSERT_EQ(1u, named.codes.size());
    EXPECT_EQ(std::nullopt, named.codes[0]);
    EXPECT_EQ("info: named\n", namedOutput.str());
}

}  // namespace P4::Test
