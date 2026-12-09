// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "frontends/parsers/parserDriver.h"
#include "test/gtest/helpers.h"

namespace P4::Test {
namespace {

class ParserSourceMapping : public P4CTest, public ::testing::WithParamInterface<bool> {
 protected:
    std::string parseErrors(const std::string &source, unsigned sourceLine = 1) {
        AutoCompileContext context(std::make_unique<GTestContext>());
        std::ostringstream terminal;
        auto &reporter = BaseCompileContext::get().errorReporter();
        reporter.setOutputStream(&terminal);
        std::istringstream input(source);
#ifdef SUPPORT_P4_14
        if (GetParam()) {
            V1::V1ParserDriver::parse(input, "input.p4", sourceLine);
        } else
#endif
        {
            P4ParserDriver::parse(input, "input.p4", sourceLine);
        }
        return terminal.str();
    }
};

TEST_P(ParserSourceMapping, UnterminatedEscapedQuoteDoesNotConsumeNextLine) {
    // The quote in the comment must not close the marker on the previous line.
    auto errors = parseErrors(R"(#line 20 "previous.p4"
#line 90 "missing\"
true; // "
)");
    EXPECT_NE(errors.find("previous.p4(20):Unterminated filename in line directive"),
              std::string::npos)
        << errors;
    EXPECT_NE(errors.find("previous.p4(21):syntax error, unexpected TRUE"), std::string::npos)
        << errors;
}

TEST_P(ParserSourceMapping, InvalidFilenameEscapeKeepsPreviousMapping) {
    auto errors = parseErrors(R"(#line 20 "previous.p4"
#line 90 "broken\q.p4"
true;
)");
    EXPECT_NE(errors.find("previous.p4(20):Invalid filename in line directive:"), std::string::npos)
        << errors;
    EXPECT_NE(errors.find("previous.p4(21):syntax error, unexpected TRUE"), std::string::npos)
        << errors;
}

TEST_P(ParserSourceMapping, FilenameAndNumberOnlyMarkers) {
    auto errors = parseErrors(R"(# 20 "mapped \"%.p4" 2
#line 40
true;
)");
    EXPECT_NE(errors.find("mapped \"%.p4(40):syntax error, unexpected TRUE"), std::string::npos)
        << errors;
}

TEST_P(ParserSourceMapping, InitialLineOffset) {
    auto errors = parseErrors("true;", 12);
    EXPECT_NE(errors.find("input.p4(12):syntax error, unexpected TRUE"), std::string::npos)
        << errors;
}

TEST_P(ParserSourceMapping, UnsignedLineMarkersPreserveWrappedSourceMapping) {
    auto errors = parseErrors("#line 4294967281\n" + std::string(16, '\n') + "true;");
    EXPECT_NE(errors.find("input.p4(1):syntax error, unexpected TRUE"), std::string::npos)
        << errors;
}

#ifdef SUPPORT_P4_14
INSTANTIATE_TEST_SUITE_P(P4_14, ParserSourceMapping, ::testing::Values(true));
#endif
INSTANTIATE_TEST_SUITE_P(P4_16, ParserSourceMapping, ::testing::Values(false));

}  // namespace
}  // namespace P4::Test
