/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include <utility>

#include "backends/p4fmt/formatTokens.h"
#include "backends/p4fmt/syntaxRecovery.h"

namespace P4::P4Fmt {
namespace {

TEST(P4FmtSource, LosslessPartition) {
    const FormatTokens source("// header\r\nbit<8> x = 8w0xff; /* body */ \"//\\\"#\"\n");
    ASSERT_TRUE(source.complete);
    std::string reconstructed;
    size_t end = 0;
    for (const auto &token : source.tokens) {
        EXPECT_EQ(end, token.begin);
        EXPECT_GT(token.end, token.begin);
        reconstructed += source.spelling(token);
        end = token.end;
    }
    EXPECT_EQ(source.source, reconstructed);
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(source));
}

TEST(P4FmtSource, PreservesCommentsAtEveryBoundary) {
    const FormatTokens source("// header\nx=/* value */1; // tail\n/* eof */");
    EXPECT_EQ(SyntaxRecovery::reconcile(source, "x = 1;\n"),
              "// header\nx =/* value */1; // tail\n/* eof */");
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("{/* empty */}"), "{\n}\n"),
              "{/* empty */}\n");
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("// only"), ""), "// only");
}

TEST(P4FmtSource, RejectsChangesToSpellingAndTokenBoundaries) {
    for (const auto &[before, after] : {
             std::pair{"x=0x01;", "x = 1;"},
             std::pair{"x=(1);", "x = 1;"},
             std::pair{"a + +b", "a ++ b"},
             std::pair{"a > > b", "a >> b"},
             std::pair{"a / * b", "a /* b */"},
             std::pair{"a b", "ab"},
             std::pair{"@ pragma(1)", "@pragma(1)"},
             std::pair{"x;", "x; y;"},
             std::pair{"x; y;", "x;"},
         }) {
        EXPECT_FALSE(SyntaxRecovery::reconcile(FormatTokens(before), after)) << before;
    }
}

TEST(P4FmtSource, PreservesUnsupportedInput) {
    // cpp also splices with spaces or tabs after the backslash, and before a lone CR line end.
    for (auto text : {"x\\\ny", "// comment\\\r\ncontinued", "// comment\\   \nx=1; y=2;",
                      "// comment\\\t\r\ncontinued", "// comment\\\rcontinued", "/* unterminated",
                      "\"unterminated", "a = b ## c;\n", "x = __LINE__;\n"}) {
        EXPECT_TRUE(SyntaxRecovery::preserveWholeFile(FormatTokens(text))) << text;
    }
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(FormatTokens("x; // a\\ b\n")));
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(FormatTokens("{#}")));
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(FormatTokens("\"#define X\" /* # */")));
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(FormatTokens("#include <x.p4>\n#vendor y\n")));
}

TEST(P4FmtSource, SpliceBeforeCommentRecognition) {
    const std::string text = "/\\\n/ comment\\\r\ncontinued\nfoo\\\nbar +\\\n + value";
    const FormatTokens source(text);
    ASSERT_TRUE(source.complete);
    std::string reconstructed;
    std::vector<std::string_view> logical;
    for (const auto &token : source.tokens) {
        reconstructed += source.spelling(token);
        if (token.kind != FormatTokens::Kind::Whitespace)
            logical.push_back(source.logicalSpelling(token));
    }
    EXPECT_EQ(reconstructed, text);
    ASSERT_EQ(logical.size(), 5u);
    EXPECT_EQ(logical[0], "// commentcontinued");
    EXPECT_EQ(logical[1], "foobar");
    EXPECT_EQ(logical[2], "+");
    EXPECT_EQ(logical[3], "+");
}

TEST(P4FmtSource, PragmaIsAWholeWord) {
    const FormatTokens pragma("@pragma x");
    EXPECT_EQ(pragma.logicalSpelling(pragma.tokens[0]), "@pragma");

    const FormatTokens annotation("@pragmatic x");
    EXPECT_EQ(annotation.logicalSpelling(annotation.tokens[0]), "@");
    EXPECT_EQ(annotation.logicalSpelling(annotation.tokens[1]), "pragmatic");
}

TEST(P4FmtSource, EmptyInput) {
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens(""), ""), "");
    EXPECT_TRUE(FormatTokens("").tokens.empty());
}

TEST(P4FmtSource, CleansPrinterWhitespace) {
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("x; y;"), "x; \t\n    y;\n\n"),
              "x;\n    y;\n");
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("x; // keep  \n"), "x;\n\n"),
              "x; // keep  \n");
}

TEST(P4FmtSource, KeepsDirectiveLinesLikeComments) {
    // The example from #6042: ToP4 aligns the fields across the #ifdef.
    const FormatTokens source(
        "#include <core.p4>\n#define WIDTH 8\n\nheader S {\n    bit<WIDTH> a;\n#ifdef FEATURE\n"
        "    bit<16> b;\n#endif\n    bit<128> c;\n}\n");
    EXPECT_EQ(
        SyntaxRecovery::reconcile(
            source, "header S {\n    bit<WIDTH> a;\n    bit<16>    b;\n    bit<128>   c;\n}\n\n"),
        "#include <core.p4>\n#define WIDTH 8\n\nheader S {\n    bit<WIDTH> a;\n#ifdef FEATURE\n"
        "    bit<16>    b;\n#endif\n    bit<128>   c;\n}\n");
}

TEST(P4FmtSource, KeepsBothBranchesOfAConditional) {
    // word.p4 from #6043: the parser sees both typedefs and both must come back.
    const std::string text =
        "#ifdef WIDE\ntypedef bit<16> Word;\n#else\ntypedef bit<8> Word;\n#endif\n";
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens(text),
                                        "typedef bit<16> Word;\ntypedef bit<8> Word;\n"),
              text);
}

TEST(P4FmtSource, NoSpaceInsideAPreprocessingNumber) {
    // 0xe+V is one preprocessing number. With a space, cpp would expand V (#6042).
    const FormatTokens source(
        "const bit<8> V=1;\n#define V 2\n\ncontrol C(out bit<8> y) {\n    apply {\n"
        "        y=0xe+V;\n    }\n}\n");
    EXPECT_EQ(SyntaxRecovery::reconcile(source,
                                        "const bit<8> V = 1;\ncontrol C(out bit<8> y) {\n"
                                        "    apply {\n        y = 0xe + V;\n    }\n}\n\n"),
              "const bit<8> V = 1;\n#define V 2\n\ncontrol C(out bit<8> y) {\n    apply {\n"
              "        y = 0xe+V;\n    }\n}\n");
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("a=1..M;"), "a = 1 .. M;\n"), "a = 1..M;\n");
    // Joining 1 .. M into one number would hide M from the preprocessor.
    EXPECT_FALSE(SyntaxRecovery::reconcile(FormatTokens("a = 1 .. M;"), "a = 1..M;\n"));
}

TEST(P4FmtSource, KeepsSpacingInsideMacroArguments) {
    // STR turns its argument into a string, so a space added there changes the program.
    const std::string defines = "#define STR(x) #x\n#define SELECT(x) STR\n";
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens(defines + "const string s=STR(a+b);\n"),
                                        "const string s = STR(a + b);\n"),
              defines + "const string s = STR(a+b);\n");
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens(defines + "const string s=SELECT(0)(a+b);\n"),
                                        "const string s = SELECT(0)(a + b);\n"),
              defines + "const string s = SELECT(0)(a+b);\n");
    // Any name can be a macro, even the keyword if, since cpp runs before the P4 lexer.
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("const string s=while(a+b);\n"),
                                        "const string s = while(a + b);\n"),
              "const string s = while(a+b);\n");
    const std::string ifMacro = "#define if(x) if (#x == \"v==1\")\n";
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens(ifMacro + "if(v==1) { o=1; }\n"),
                                        "if (v == 1) {\n    o = 1;\n}\n"),
              ifMacro + "if (v==1) {\n    o = 1;\n}\n");
    // A cast is not a call, so its operand is still formatted.
    EXPECT_EQ(
        SyntaxRecovery::reconcile(FormatTokens("x=(bit<8>)(a+b);\n"), "x = (bit<8>)(a + b);\n"),
        "x = (bit<8>)(a + b);\n");
}

TEST(P4FmtSource, KeepsLinesAfterAnOpenQuote) {
    // cpp ends a quote at the line end, so it sees no macro names after the closing b".
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("@name(\"a\nb\") T x=1; T y=N;\n  T z=N;\n"),
                                        "@name(\"a\nb\") T x = 1;\nT y = N;\nT z = N;\n"),
              "@name(\"a\nb\") T x=1; T y=N;\nT z = N;\n");
    // Joining the lines would hide N.
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("@name(\"a\nb\")\n@id(N) T x=1;\n"),
                                        "@name(\"a\nb\") @id(N) T x = 1;\n"),
              "@name(\"a\nb\")\n@id(N) T x = 1;\n");
    // A lone quote in an annotation does the same.
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("@doc(it's) T x=1; T y=N;\n"),
                                        "@doc(it's) T x = 1;\nT y = N;\n"),
              "@doc(it's) T x=1; T y=N;\n");
    // A string that ends on its own line hides nothing.
    EXPECT_EQ(SyntaxRecovery::reconcile(FormatTokens("@name(\"a b\") T x=1; T y=N;\n"),
                                        "@name(\"a b\") T x = 1;\nT y = N;\n"),
              "@name(\"a b\") T x = 1;\nT y = N;\n");
}

TEST(P4FmtSource, PreservesDirectivesInsideMacroArguments) {
    // With FEATURE defined, STR would see the spaces the printer adds inside a+b.
    const std::string text =
        "#define STR(x) #x\nconst string s=STR(\n#ifdef FEATURE\na+b\n#endif\n);\n";
    EXPECT_EQ(SyntaxRecovery::preservationReason(FormatTokens(text)),
              "directive inside possible macro arguments");
    EXPECT_FALSE(SyntaxRecovery::preserveWholeFile(
        FormatTokens("const string s=STR(a+b);\n#ifdef FEATURE\n#endif\n")));
}

TEST(P4FmtSource, RejectsDirectivesOnlyThePrinterHas) {
    EXPECT_FALSE(SyntaxRecovery::reconcile(FormatTokens("a; b;"), "a;\n#include <core.p4>\nb;\n"));
}

}  // namespace
}  // namespace P4::P4Fmt
