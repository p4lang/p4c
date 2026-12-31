// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
// SPDX-License-Identifier: Apache-2.0

#include "lib/log.h"

#include <gtest/gtest.h>

#include <set>
#include <sstream>
#include <vector>

namespace P4::Test {

namespace {
template <typename T>
std::string render(const T &container) {
    std::ostringstream out;
    out << container;
    return out.str();
}
}  // namespace

TEST(FormatContainer, EmptyContainerHasNoInnerPadding) {
    EXPECT_EQ("[]", render(std::vector<int>{}));
    EXPECT_EQ("()", render(std::set<int>{}));
}

TEST(FormatContainer, NonEmptyContainerHasNoOuterPadding) {
    // Spaces separate elements from each other, but not from the
    // delimiters: "[1, 2, 3]", not "[ 1, 2, 3 ]".
    EXPECT_EQ("[1, 2, 3]", render(std::vector<int>{1, 2, 3}));
    EXPECT_EQ("[42]", render(std::vector<int>{42}));
    EXPECT_EQ("(5, 6, 7)", render(std::set<int>{5, 6, 7}));
}

TEST(DebugSpec, StarBeforeCharacterClass) {
    Log::addDebugSpec("testTrace*[_0-9]end:3,testTrace*:1");
    EXPECT_EQ(3, Log::Detail::fileLogLevel("testTrace_end.cpp"));
    EXPECT_EQ(3, Log::Detail::fileLogLevel("dir/testTraceParser2end.h"));
    EXPECT_EQ(3, Log::Detail::fileLogLevel("testTrace1end2end"));
    EXPECT_EQ(3, Log::Detail::fileLogLevel("testTrace1extra2end.cpp"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testTraceParserXend.cpp"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testTrace2endExtra.cpp"));
}

TEST(DebugSpec, StarBeforeNegatedClass) {
    Log::addDebugSpec("testProbe*[^0-9]x:2,testProbe*:1");
    EXPECT_EQ(2, Log::Detail::fileLogLevel("testProbe123ax.cpp"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testProbe123x.cpp"));
}

TEST(DebugSpec, LeadingClosingBracketIsLiteral) {
    Log::addDebugSpec("testBracket[]a]:3,testBracket*:1");
    EXPECT_EQ(3, Log::Detail::fileLogLevel("testBracket].cpp"));
    EXPECT_EQ(3, Log::Detail::fileLogLevel("testBracketa.cpp"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testBracketb.cpp"));

    Log::addDebugSpec("testNegated[^]]:2,testNegated*:1");
    EXPECT_EQ(2, Log::Detail::fileLogLevel("testNegatedb.cpp"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testNegated].cpp"));
}

TEST(DebugSpec, RetryAfterPartialMatch) {
    Log::addDebugSpec("testRetry*ab*[xy]z:4,testRetry*:1");
    EXPECT_EQ(4, Log::Detail::fileLogLevel("testRetryaabxyz.h"));
    EXPECT_EQ(4, Log::Detail::fileLogLevel("testRetryabxz"));
    EXPECT_EQ(1, Log::Detail::fileLogLevel("testRetryabz"));
}

}  // namespace P4::Test
