// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "frontends/common/parseInput.h"
#include "frontends/p4/toP4/toP4.h"
#include "frontends/parsers/parserDriver.h"
#include "helpers.h"
#include "ir/ir.h"
#include "lib/sourceCodeBuilder.h"

namespace P4::Test {

namespace {

/// Parses @p source in a fresh compile context and prints it back with ToP4.
std::optional<std::string> reprint(const std::string &source) {
    AutoCompileContext autoContext(std::make_unique<GTestContext>());
    const auto *program = parseP4String(source);
    if (program == nullptr || ::P4::errorCount() > 0) return std::nullopt;
    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    program->apply(top4);
    return std::string(builder.toString());
}

std::string printLiteral(const IR::StringLiteral *literal) {
    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    literal->apply(top4);
    return std::string(builder.toString());
}

const IR::P4Program *parseLayoutProgram() {
    std::istringstream source(R"(
        struct S { bit<8> x; bit<128> longer; }
        control C(in S h) {
            table t {
                key = { h.x : exact; h.longer : exact; }
                actions = {}
            }
            apply {}
        }
    )");
    return P4ParserDriver::parse(source, "top4-test.p4");
}

}  // namespace

struct ToP4Test : P4CTest {};

TEST_F(ToP4Test, StringLiteralsSurviveReprinting) {
    // The lexer keeps escape sequences and newlines of a string literal as written.
    const std::vector<std::string> literals = {
        R"("")",          R"("plain")",
        R"("a\"b")",      R"("a\\b")",
        R"("a\\\"b")",    R"("a\nb")",
        R"("caf\u00e9")", "\"line1\nline2\"",
        "\"tab\there\"",  "\"line1\n    line2\n\"",
        R"("\\")",
    };
    for (const auto &literal : literals) {
        const std::string source = "extern E { E(string s); }\nE(" + literal + ") e;\n";
        const auto first = reprint(source);
        ASSERT_TRUE(first) << literal;
        EXPECT_NE(std::string::npos, first->find("E(" + literal + ")"))
            << "The literal is not printed as written:\n"
            << *first;
        const auto second = reprint(*first);
        ASSERT_TRUE(second) << literal;
        EXPECT_EQ(*first, *second) << literal;
    }
}

TEST_F(ToP4Test, QuotesThatTheLexerCannotProduceAreEscaped) {
    // Unescaped quotes from IR transforms must be escaped so output stays parseable.
    EXPECT_EQ(R"("a\"b")", printLiteral(IR::StringLiteral::get("a\"b"_cs)));
    // Already-escaped quotes and backslashes escaping other characters stay untouched
    EXPECT_EQ(R"("a\"b")", printLiteral(IR::StringLiteral::get(R"(a\"b)"_cs)));
    EXPECT_EQ(R"("a\\")", printLiteral(IR::StringLiteral::get(R"(a\\)"_cs)));
    // An even number of backslashes leaves the trailing quote unescaped.
    EXPECT_EQ(R"("a\\\"b")", printLiteral(IR::StringLiteral::get(R"(a\\"b)"_cs)));
}

TEST_F(ToP4Test, DefaultLayout) {
    const auto *program = parseLayoutProgram();
    ASSERT_NE(program, nullptr);
    Util::SourceCodeBuilder builder;
    ToP4 printer(builder, false);
    program->apply(printer);
    const auto output = builder.toString();
    EXPECT_NE(output.find("    bit<8>   x;\n    bit<128> longer;"), std::string::npos);
    EXPECT_NE(output.find("            h.x     : exact;\n            h.longer: exact;"),
              std::string::npos);

    // Explicit default options and the ostream API must preserve the same output.
    std::ostringstream stream;
    ToP4 streamPrinter(&stream, false, ToP4FormattingOptions{});
    program->apply(streamPrinter);
    EXPECT_EQ(stream.str(), output);
}

TEST_F(ToP4Test, SharedIndentWidth) {
    ToP4FormattingOptions options;
    options.indentWidth = 2;
    Util::SourceCodeBuilder irBuilder;
    ToP4 irPrinter(irBuilder, false, options);
    parseLayoutProgram()->apply(irPrinter);
    EXPECT_NE(irBuilder.toString().find("\n  bit<8>"), std::string::npos);

    std::ostringstream stream;
    ToP4 streamPrinter(&stream, false, options);
    parseLayoutProgram()->apply(streamPrinter);
    EXPECT_EQ(stream.str(), irBuilder.toString());

    Util::SourceCodeBuilder sourceBuilder;
    ToP4 sourcePrinter(sourceBuilder, false, options);
    sourcePrinter.printSource({{"control C() {", "", SourceFragment::Break::None, 0},
                               {"apply {}", "", SourceFragment::Break::Line, 1},
                               {"}", "", SourceFragment::Break::Line, 0},
                               {"", "", SourceFragment::Break::Line, 0}});
    EXPECT_EQ(sourceBuilder.toString(), "control C() {\n  apply {}\n}\n");
}

TEST_F(ToP4Test, PrintSourceBreaks) {
    Util::SourceCodeBuilder builder;
    ToP4 printer(builder, false);
    printer.printSource({{"a", "", SourceFragment::Break::None, 0},
                         {"b", " /* c */ ", SourceFragment::Break::Original, 0},
                         {"c", "", SourceFragment::Break::Space, 0},
                         {"d", "", SourceFragment::Break::BlankLine, 1},
                         {"", "", SourceFragment::Break::Line, 0}});
    EXPECT_EQ(builder.toString(), "a /* c */ b c\n\n    d\n");
}

TEST_F(ToP4Test, IndependentAlignmentOptions) {
    const auto *program = parseLayoutProgram();
    ASSERT_NE(program, nullptr);
    for (bool alignFields : {false, true}) {
        for (bool alignKeys : {false, true}) {
            SCOPED_TRACE(::testing::Message() << alignFields << ", " << alignKeys);
            ToP4FormattingOptions options;
            options.alignStructFields = alignFields;
            options.alignTableKeys = alignKeys;
            Util::SourceCodeBuilder builder;
            ToP4 printer(builder, false, std::filesystem::path("top4-test.p4"), options);
            program->apply(printer);
            const auto output = builder.toString();
            EXPECT_NE(output.find(alignFields ? "bit<8>   x;" : "bit<8> x;"), std::string::npos);
            EXPECT_NE(output.find(alignKeys ? "h.x     : exact;" : "h.x: exact;"),
                      std::string::npos);

            // Each combination must still produce parseable P4.
            std::istringstream formatted(output);
            EXPECT_NE(P4ParserDriver::parse(formatted, "formatted.p4"), nullptr);
        }
    }
}

}  // namespace P4::Test
