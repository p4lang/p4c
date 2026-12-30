/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 * SPDX-License-Identifier: Apache-2.0
 */

#include <unistd.h>

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "backends/p4fmt/formatTokens.h"
#include "backends/p4fmt/options.h"
#include "backends/p4fmt/p4fmt.h"
#include "lib/compile_context.h"
#include "lib/error.h"

namespace P4::P4Fmt {
namespace {

using Macros = std::vector<std::pair<std::string, std::string>>;

/// Where a macro is defined. p4fmt only sees the first one.
enum class DefinedIn { File, Header, CommandLine };

/// True for a line the preprocessor adds to name the file and line, like # 1 "test.p4".
bool isLineMarker(std::string_view line) {
    if (line.substr(0, 2) != "# ") return false;
    const auto end = line.find_first_not_of("0123456789", 2);
    return end != std::string_view::npos && end > 2 && line.substr(end, 2) == " \"";
}

class P4FmtPreprocessor : public ::testing::TestWithParam<DefinedIn> {
 protected:
    /// p4c reports a failed preprocessor run here.
    AutoCompileContext context{std::make_unique<P4FmtContext>()};
    std::filesystem::path folder;

    void SetUp() override {
        std::string name = ::testing::TempDir() + "p4fmt-XXXXXX";
        ASSERT_NE(mkdtemp(name.data()), nullptr);
        folder = name;
    }
    void TearDown() override { std::filesystem::remove_all(folder); }

    static void write(const std::filesystem::path &file, const std::string &text) {
        std::ofstream(file, std::ios::binary) << text;
    }

    /// The tokens p4c gets for this text from its own preprocessor command, one space apart.
    std::string preprocess(const std::string &text, const std::string &flags) const {
        P4fmtOptions options;
        options.file = folder / "test.p4";
        options.preprocessor_options = flags;
        write(options.file, text);
        std::string output;
        if (auto stream = options.preprocess()) {
            for (int c = fgetc(stream->get()); c != EOF; c = fgetc(stream->get())) output += c;
        }
        EXPECT_EQ(::P4::errorCount(), 0U) << "the preprocessor failed";

        // Only line markers are dropped, so pragma lines and other # lines are compared too.
        std::string kept;
        std::istringstream lines(output);
        for (std::string line; std::getline(lines, line);) {
            if (!isLineMarker(line)) kept += line + "\n";
        }
        const FormatTokens tokens(kept);
        std::string result;
        for (const auto &token : tokens.tokens) {
            if (token.kind != FormatTokens::Kind::Token) continue;
            if (!result.empty()) result += ' ';
            result += tokens.spelling(token);
        }
        return result;
    }

    /// Formats source and returns the result. p4c must get these tokens before and after.
    std::string format(const Macros &macros, const std::string &source,
                       const std::string &tokens) const {
        std::string definitions;
        std::string flags;
        for (const auto &[name, body] : macros) {
            if (GetParam() == DefinedIn::CommandLine) {
                flags += " -D'" + name + "=" + body + "'";
            } else {
                definitions += "#define " + name + " " + body + "\n";
            }
        }
        if (GetParam() == DefinedIn::Header) {
            write(folder / "macros.h", definitions);
            definitions = "#include \"macros.h\"\n";
        }

        write(folder / "test.p4", definitions + source);
        const auto formatted = getFormattedOutput(folder / "test.p4", false);
        if (!formatted) {
            ADD_FAILURE() << "no output";
            return "";
        }
        EXPECT_EQ(preprocess(definitions + source, flags), tokens);
        EXPECT_EQ(preprocess(*formatted, flags), tokens);
        EXPECT_EQ(formatted->substr(0, definitions.size()), definitions);
        return formatted->substr(definitions.size());
    }
};

TEST_P(P4FmtPreprocessor, StringifiedArguments) {
    const Macros macros = {{"STR(x)", "#x"}, {"SELECT(x)", "STR"}, {"LIST(...)", "#__VA_ARGS__"}};
    const std::string tokens = "const string s = \"a+b\" ;";
    EXPECT_EQ(format(macros, "const string  s=STR(a+b);\n", tokens),
              "const string s = STR(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=STR (a+b);\n", tokens),
              "const string s = STR(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=SELECT(0)(a+b);\n", tokens),
              "const string s = SELECT(0)(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=LIST(a,b+c);\n", "const string s = \"a,b+c\" ;"),
              "const string s = LIST(a,b+c);\n");
}

TEST_P(P4FmtPreprocessor, KeywordAsMacroName) {
    EXPECT_EQ(format({{"if(x)", "if (#x == \"v==1\")"}},
                     "control C(in bit<8> v, out bit<8> o) {\n"
                     "  apply { if(v==1) { o=1; } else { o=2; } }\n"
                     "}\n",
                     "control C ( in bit < 8 > v , out bit < 8 > o ) { apply { "
                     "if ( \"v==1\" == \"v==1\" ) { o = 1 ; } else { o = 2 ; } } }"),
              "control C(in bit<8> v, out bit<8> o) {\n"
              "    apply {\n"
              "        if (v==1) {\n"
              "            o = 1;\n"
              "        } else {\n"
              "            o = 2;\n"
              "        }\n"
              "    }\n"
              "}\n");
}

TEST_P(P4FmtPreprocessor, TextNextToANumber) {
    // 0xe+V is one preprocessing number, so V is a macro only in y.
    EXPECT_EQ(format({{"V", "2"}}, "const bit<8>  x=0xe+V;\nconst bit<8>  y=0xf+V;\n",
                     "const bit < 8 > x = 0xe + V ; const bit < 8 > y = 0xf + 2 ;"),
              "const bit<8> x = 0xe+V;\nconst bit<8> y = 0xf + V;\n");
    // With spaces, 0xe and + are separate tokens for the preprocessor, so V is a macro.
    EXPECT_EQ(format({{"V", "2"}}, "const bit<8>  z=0xe + V;\n", "const bit < 8 > z = 0xe + 2 ;"),
              "const bit<8> z = 0xe + V;\n");
}

TEST_P(P4FmtPreprocessor, QuotesThePreprocessorReadsDifferently) {
    // The closing b" opens a quote for the preprocessor, so N is no macro in x but one in y.
    const std::string name = "@name(\"a\nb\") const bit<8>  x=N;\nconst bit<8>  y=N;\n";
    EXPECT_EQ(format({{"N", "2"}}, name,
                     "@ name ( \"a\nb\" ) const bit < 8 > x = N ; const bit < 8 > y = 2 ;"),
              name);
    // The second line of s is code for the preprocessor, so a comment starts there and hides t.
    const std::string comment =
        "const string s = \"a\n/* b\";\nconst string t = \"*/\"; const bit<8>  x=N;\n";
    EXPECT_EQ(format({{"N", "2"}}, comment,
                     "const string s = \"a\n/* b\" ; const string t = \"*/\" ; "
                     "const bit < 8 > x = N ;"),
              comment);
    // The single quote hides the /* from the preprocessor, so the second line is code for it.
    const std::string quote = "@doc(it's) /*\n it's */ const bit<8>  x=N; const bit<8>  y=N;\n";
    EXPECT_EQ(format({{"N", "2"}}, quote,
                     "@ doc ( it ' s ) const bit < 8 > x = N ; const bit < 8 > y = N ;"),
              quote);
}

TEST_P(P4FmtPreprocessor, Trigraphs) {
    // The \? keeps the C++ compiler from reading ??/ as a trigraph here.
    const std::string comment = "// ?\?/\n";
    // As a trigraph, ??/ would be a backslash and join y to the comment.
    EXPECT_EQ(format({{"N", "2"}}, "const bit<8>  x=1; " + comment + "const bit<8>  y=N;\n",
                     "const bit < 8 > x = 1 ; const bit < 8 > y = 2 ;"),
              "const bit<8> x = 1; " + comment + "const bit<8> y = N;\n");
}

TEST_P(P4FmtPreprocessor, PragmaAndDirectiveLines) {
    // An unknown # line and an @pragma line both reach p4c with N expanded.
    EXPECT_EQ(format({{"N", "2"}}, "#vendor N\nconst bit<8>  x=N;\n",
                     "# vendor 2 const bit < 8 > x = 2 ;"),
              "#vendor N\nconst bit<8> x = N;\n");
    // ToP4 prints this annotation as @size(N), so the file comes back unchanged.
    const std::string pragma = "@pragma size N\nconst bit<8>  x=N;\n";
    EXPECT_EQ(format({{"N", "2"}}, pragma, "@pragma size 2 const bit < 8 > x = 2 ;"), pragma);
}

TEST_P(P4FmtPreprocessor, ReturnedUnchanged) {
    const Macros macros = {{"STR(x)", "#x"}, {"FEATURE", "1"}};
    // #line gives y the same value wherever the macros are defined.
    const std::string line = "#line 7\nconst bit<8>  x=1; const bit<32>  y=__LINE__;\n";
    EXPECT_EQ(format(macros, line, "const bit < 8 > x = 1 ; const bit < 32 > y = 7 ;"), line);
    // The backslash joins x and y to the comment, even with spaces after it.
    const std::string splice =
        "// c \\  \nconst bit<8>  x=1; const bit<8>  y=2;\nconst bit<8>  z=3;\n";
    EXPECT_EQ(format(macros, splice, "const bit < 8 > z = 3 ;"), splice);
    // The preprocessor handles the #ifdef inside the arguments of STR.
    const std::string directive = "const string  s=STR(\n#ifdef FEATURE\na+b\n#endif\n);\n";
    EXPECT_EQ(format(macros, directive, "const string s = \"a+b\" ;"), directive);
}

INSTANTIATE_TEST_SUITE_P(Macros, P4FmtPreprocessor,
                         ::testing::Values(DefinedIn::File, DefinedIn::Header,
                                           DefinedIn::CommandLine),
                         [](const auto &info) {
                             switch (info.param) {
                                 case DefinedIn::File:
                                     return "InTheFile";
                                 case DefinedIn::Header:
                                     return "InAHeader";
                                 default:
                                     return "OnTheCommandLine";
                             }
                         });

}  // namespace
}  // namespace P4::P4Fmt
