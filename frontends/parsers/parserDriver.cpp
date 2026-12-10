#include "parserDriver.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <string_view>

#include "absl/strings/escaping.h"
#include "absl/strings/str_format.h"
#include "frontends/common/constantFolding.h"
#include "frontends/common/options.h"
#include "frontends/parsers/p4/p4AnnotationLexer.hpp"
#include "frontends/parsers/p4/p4lexer.hpp"
#include "frontends/parsers/p4/p4parser.hpp"
#include "lib/error.h"
#include "lib/fdstream.h"

namespace P4 {

AbstractParserDriver::AbstractParserDriver() : sources(new Util::InputSources()) {}

AbstractParserDriver::~AbstractParserDriver() {}

void AbstractParserDriver::onReadToken(const char *text) {
    auto posBeforeToken = sources->getCurrentPosition();
    sources->appendText(text);
    auto posAfterToken = sources->getCurrentPosition();
    yylloc = Util::SourceInfo(sources, posBeforeToken, posAfterToken);
}

void AbstractParserDriver::onReadLineNumber(const char *text) {
    char *last;
    errno = 0;
    auto line = strtoul(text, &last, 10);
    const bool consumedEntireToken = strlen(last) == 0;
    if (errno != 0 || !consumedEntireToken || line > std::numeric_limits<unsigned>::max()) {
        auto &context = BaseCompileContext::get();
        context.errorReporter().parser_error(sources, "Error parsing line number %s", text);
        return;
    }
    lineDirectiveLine = line;
}

void AbstractParserDriver::onReadComment(const char *text, bool lineComment) {
    sources->addComment(yylloc, lineComment, cstring(text));
}

void AbstractParserDriver::onReadFileName(const char *text) {
    std::string filename;
    std::string error;
    if (!absl::CUnescape(std::string_view(text + 1, strlen(text) - 2), &filename, &error)) {
        lineDirectiveLine.reset();
        BaseCompileContext::get().errorReporter().parser_error(
            yylloc, "Invalid filename in line directive: " + error);
        return;
    }
    lineDirectiveFile = cstring(filename);
}

void AbstractParserDriver::onReadUnterminatedFileName() {
    lineDirectiveLine.reset();
    BaseCompileContext::get().errorReporter().parser_error(
        yylloc, "Unterminated filename in line directive");
}

void AbstractParserDriver::onReadLineDirectiveEnd() {
    // The newline token has already advanced the input to the next physical line.
    if (lineDirectiveLine) {
        auto directiveLine = yylloc.getStart().getLineNumber();
        auto file = lineDirectiveFile;
        if (file.isNull()) file = sources->getSourceLine(directiveLine).fileName;
        sources->mapLine(file.string(), *lineDirectiveLine, directiveLine);
    }
    lineDirectiveLine.reset();
    lineDirectiveFile = nullptr;
}

void AbstractParserDriver::onReadIdentifier(cstring id) { lastIdentifier = id; }

void AbstractParserDriver::onParseError(const Util::SourceInfo &location,
                                        const std::string &message) {
    static const std::string_view unexpectedIdentifierError = "syntax error, unexpected IDENTIFIER";
    static const std::string_view unexpectedTypeIdentifierError =
        "syntax error, unexpected TYPE_IDENTIFIER";
    auto &context = BaseCompileContext::get();
    if (message == unexpectedIdentifierError || message == unexpectedTypeIdentifierError) {
        context.errorReporter().parser_error(
            location, absl::StrFormat("%s \"%s\"", message, lastIdentifier.c_str()));
    } else {
        context.errorReporter().parser_error(location, message);
    }
}

P4ParserDriver::P4ParserDriver() : structure(new Util::ProgramStructure) {}

bool P4ParserDriver::parse(AbstractP4Lexer &lexer, std::string_view sourceFile,
                           unsigned sourceLine /* = 1 */) {
    // Create and configure the parser.
    P4Parser parser(*this, lexer);

#ifdef YYDEBUG
    if (const char *p = getenv("YYDEBUG")) parser.set_debug_level(atoi(p));
    structure->setDebug(parser.debug_level() != 0);
#endif

    // Provide an initial source location.
    // mapLine describes the line following a directive; here the first physical
    // line itself is sourceLine, without a preceding directive.
    sources->mapLine(sourceFile, sourceLine + 1);

    // Parse.
    if (parser.parse() != 0) return false;
    structure->endParse();
    return true;
}

/* static */ const IR::P4Program *P4ParserDriver::parse(std::istream &in,
                                                        std::string_view sourceFile,
                                                        unsigned sourceLine /* = 1 */) {
    LOG1("Parsing P4-16 program " << sourceFile);

    P4ParserDriver driver;
    P4Lexer lexer(in);
    if (!driver.parse(lexer, sourceFile, sourceLine)) return nullptr;
    IR::P4Program *rv = driver.result->to<IR::P4Program>();
    BUG_CHECK(rv, "parse result is not a program?");
    return rv;
}

/* static */ const IR::P4Program *P4ParserDriver::parse(FILE *in, std::string_view sourceFile,
                                                        unsigned sourceLine /* = 1 */) {
    FdStream inputStream(in);
    return parse(inputStream, sourceFile, sourceLine);
}

/* static */ std::pair<const IR::P4Program *, const Util::InputSources *>
P4ParserDriver::parseProgramSources(std::istream &in, std::string_view sourceFile,
                                    unsigned sourceLine /* = 1 */) {
    P4ParserDriver driver;
    P4Lexer lexer(in);
    if (!driver.parse(lexer, sourceFile, sourceLine)) {
        return {nullptr, nullptr};
    }

    auto *program = driver.result->to<IR::P4Program>();
    BUG_CHECK(program, "parse result is not a program?");
    const Util::InputSources *sources = driver.sources;

    return {program, sources};
}

/*static */ std::pair<const IR::P4Program *, const Util::InputSources *>
P4ParserDriver::parseProgramSources(FILE *in, std::string_view sourceFile,
                                    unsigned sourceLine /* = 1 */) {
    FdStream inputStream(in);
    return parseProgramSources(inputStream, sourceFile, sourceLine);
}

template <typename T>
const T *P4ParserDriver::parse(P4AnnotationLexer::Type type, const Util::SourceInfo &srcInfo,
                               const IR::Vector<IR::AnnotationToken> &body) {
    LOG3("Parsing P4-16 annotation " << srcInfo);

    P4AnnotationLexer lexer(type, srcInfo, body);
    if (!parse(lexer, srcInfo.getSourceFile())) {
        return nullptr;
    }

    return result->to<T>();
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseExpressionList(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::EXPRESSION_LIST, srcInfo,
                                                    body);
}

/* static */ const IR::IndexedVector<IR::NamedExpression> *P4ParserDriver::parseKvList(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::IndexedVector<IR::NamedExpression>>(P4AnnotationLexer::KV_LIST, srcInfo,
                                                                body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseConstantList(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::INTEGER_LIST, srcInfo, body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseConstantOrStringLiteralList(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(
        P4AnnotationLexer::INTEGER_OR_STRING_LITERAL_LIST, srcInfo, body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseStringLiteralList(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::STRING_LITERAL_LIST, srcInfo,
                                                    body);
}

/* static */ const IR::Expression *P4ParserDriver::parseExpression(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Expression>(P4AnnotationLexer::EXPRESSION, srcInfo, body);
}

/* static */ const IR::Constant *P4ParserDriver::parseConstant(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Constant>(P4AnnotationLexer::INTEGER, srcInfo, body);
}

/* static */ const IR::Expression *P4ParserDriver::parseConstantOrStringLiteral(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Expression>(P4AnnotationLexer::INTEGER_OR_STRING_LITERAL, srcInfo,
                                        body);
}

/* static */ const IR::StringLiteral *P4ParserDriver::parseStringLiteral(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::StringLiteral>(P4AnnotationLexer::STRING_LITERAL, srcInfo, body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseExpressionPair(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::EXPRESSION_PAIR, srcInfo,
                                                    body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseConstantPair(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::INTEGER_PAIR, srcInfo, body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseStringLiteralPair(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::STRING_LITERAL_PAIR, srcInfo,
                                                    body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseExpressionTriple(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::EXPRESSION_TRIPLE, srcInfo,
                                                    body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseConstantTriple(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::INTEGER_TRIPLE, srcInfo,
                                                    body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseStringLiteralTriple(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::STRING_LITERAL_TRIPLE,
                                                    srcInfo, body);
}

/* static */ const IR::Vector<IR::Expression> *P4ParserDriver::parseP4rtTranslationAnnotation(
    const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body) {
    P4ParserDriver driver;
    return driver.parse<IR::Vector<IR::Expression>>(P4AnnotationLexer::P4RT_TRANSLATION_ANNOTATION,
                                                    srcInfo, body);
}

bool P4ParserDriver::onReadErrorDeclaration(IR::Type_Error *error) {
    if (allErrors == nullptr) {
        allErrors = error;
        return true;
    }
    allErrors->members.append(error->members);
    return false;
}

bool P4ParserDriver::onReadMatchKindDeclaration(IR::Declaration_MatchKind *matchKind) {
    if (allMatchKinds == nullptr) {
        allMatchKinds = matchKind;
        return true;
    }
    allMatchKinds->members.append(matchKind->members);
    return false;
}

}  // namespace P4
