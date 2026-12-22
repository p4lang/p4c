/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 * SPDX-License-Identifier: Apache-2.0
 */

#include "backends/p4fmt/preprocessor.h"

#include <unistd.h>

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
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

    /// The tokens p4c gets for this text, from its own preprocessor command.
    std::vector<std::string> preprocess(const std::string &text, const std::string &flags) const {
        P4fmtOptions options;
        options.file = folder / "test.p4";
        options.preprocessor_options = flags;
        write(options.file, text);
        std::string output;
        if (auto stream = options.preprocess()) {
            for (int c = fgetc(stream->get()); c != EOF; c = fgetc(stream->get())) output += c;
        }
        EXPECT_EQ(::P4::errorCount(), 0U) << "the preprocessor failed";

        const FormatTokens tokens(output);
        const auto lineMarkers = scanDirectives(tokens);
        auto marker = lineMarkers.begin();
        std::vector<std::string> result;
        for (const auto &token : tokens.tokens) {
            while (marker != lineMarkers.end() && marker->end <= token.begin) ++marker;
            if (marker != lineMarkers.end() && marker->begin <= token.begin) continue;
            if (token.kind == FormatTokens::Kind::Token)
                result.emplace_back(tokens.spelling(token));
        }
        EXPECT_FALSE(result.empty());
        return result;
    }

    /// Formats source and returns the result, after checking that p4c gets the same tokens.
    std::string format(const Macros &macros, const std::string &source) const {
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
        EXPECT_EQ(preprocess(definitions + source, flags), preprocess(*formatted, flags));
        EXPECT_EQ(formatted->substr(0, definitions.size()), definitions);
        return formatted->substr(definitions.size());
    }
};

TEST_P(P4FmtPreprocessor, StringifiedArguments) {
    const Macros macros = {{"STR(x)", "#x"}, {"SELECT(x)", "STR"}, {"LIST(...)", "#__VA_ARGS__"}};
    EXPECT_EQ(format(macros, "const string  s=STR(a+b);\n"), "const string s = STR(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=STR (a+b);\n"), "const string s = STR(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=SELECT(0)(a+b);\n"),
              "const string s = SELECT(0)(a+b);\n");
    EXPECT_EQ(format(macros, "const string  s=LIST(a,b+c);\n"), "const string s = LIST(a,b+c);\n");
}

TEST_P(P4FmtPreprocessor, KeywordAsMacroName) {
    EXPECT_EQ(format({{"if(x)", "if (#x == \"v==1\")"}},
                     "control C(in bit<8> v, out bit<8> o) {\n"
                     "  apply { if(v==1) { o=1; } else { o=2; } }\n"
                     "}\n"),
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
    EXPECT_EQ(format({{"V", "2"}}, "const bit<8>  x=0xe+V;\nconst bit<8>  y=0xf+V;\n"),
              "const bit<8> x = 0xe+V;\nconst bit<8> y = 0xf + V;\n");
}

TEST_P(P4FmtPreprocessor, RestOfTheLineAfterAnOpenQuote) {
    // The closing b" opens a quote for the preprocessor, so N is no macro in x but one in y.
    EXPECT_EQ(format({{"N", "2"}}, "@name(\"a\nb\") const bit<8>  x=N;\nconst bit<8>  y=N;\n"),
              "@name(\"a\nb\") const bit<8>  x=N;\nconst bit<8> y = N;\n");
    EXPECT_EQ(format({{"N", "2"}}, "@name(\"a\nb\")\n@id(N) const bit<8>  x=1;\n"),
              "@name(\"a\nb\")\n@id(N) const bit<8> x = 1;\n");
    EXPECT_EQ(format({{"N", "2"}}, "@doc(it's) const bit<8> x=1; const bit<8> y=N;\n"),
              "@doc(it's) const bit<8> x=1; const bit<8> y=N;\n");
}

TEST_P(P4FmtPreprocessor, ReturnedUnchanged) {
    const Macros macros = {{"STR(x)", "#x"}, {"FEATURE", "1"}};
    for (const std::string source : {
             "const bit<8>  x=1; const bit<32>  y=__LINE__;\n",
             "// c \\  \nconst bit<8>  x=1; const bit<8>  y=2;\nconst bit<8>  z=3;\n",
             "const string  s=STR(\n#ifdef FEATURE\na+b\n#endif\n);\n",
         }) {
        EXPECT_EQ(format(macros, source), source);
    }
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
