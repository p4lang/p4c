/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_PARSERS_PARSERDRIVER_H_
#define FRONTENDS_PARSERS_PARSERDRIVER_H_

#include <cstdio>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "frontends/parsers/p4/abstractP4Lexer.hpp"
#include "frontends/parsers/p4/p4AnnotationLexer.hpp"
#include "ir/ir.h"
#include "lib/cstring.h"
#include "lib/source_file.h"

namespace P4 {

class P4Lexer;
class P4Parser;

/// The base class of ParserDrivers, which provide a high level interface to
/// parsers and lexers and manage their state. The source locations in the
/// returned IR and comments borrow their input from the active contexts.
class AbstractParserDriver {
 public:
    virtual ~AbstractParserDriver() = 0;

 protected:
    AbstractParserDriver();

    ////////////////////////////////////////////////////////////////////////////
    // Callbacks.
    ////////////////////////////////////////////////////////////////////////////

    /// Notify that the lexer read a token. @text is the matched source text.
    void onReadToken(const char *text);

    /// Notify that the lexer read a line number from a #line directive.
    void onReadLineNumber(const char *text);

    /// Notify that the lexer read a filename from a #line directive.
    void onReadFileName(const char *text);
    void onReadUnterminatedFileName();
    void onReadLineDirectiveEnd();

    /// Notify that the lexer read an identifier, @id.
    void onReadIdentifier(cstring id);

    /// Notify that an error was encountered during parsing at @location.
    /// @message is a Bison-provided human-readable explanation of the error.
    void onParseError(const Util::SourceInfo &location, const std::string &message);

    ////////////////////////////////////////////////////////////////////////////
    // Shared state manipulated directly by the lexer and parser.
    ////////////////////////////////////////////////////////////////////////////

    /// The input sources that comprise the P4 program we're parsing.
    Util::InputSources *sources;

    /// The location of the most recent token.
    Util::SourceInfo yylloc;

    /// Scratch storage for the lexer to remember its previous state.
    int saveState = -1;

 private:
    /// The pending mapping for the directive currently being read.
    std::optional<unsigned> lineDirectiveLine;
    cstring lineDirectiveFile;

    /// The last identifier we encountered. This is used for error reporting.
    cstring lastIdentifier;
};

/// A ParserDriver that can parse P4-16 programs.
class P4ParserDriver final : public AbstractParserDriver {
 public:
    enum class SymbolKind {
        Identifier,
        TemplateIdentifier,
        Type,
        TemplateType,
    };
    /**
     * Parse a P4-16 program.
     *
     * @param in    The input source to read the program from.
     * @param sourceFile  The logical source filename. This doesn't have to be a
     *                    real filename, though it normally will be. This is
     *                    used for logging and to set the initial source
     *                    location.
     * @param sourceLine  The logical source line number. For programs parsed
     *                    from a file, this will normally be 1. This is used to
     *                    set the initial source location.
     * @returns a P4Program object if parsing was successful, or null otherwise.
     */
    static IR::Ptr<IR::P4Program> parse(std::istream &in, std::string_view sourceFile,
                                        unsigned sourceLine = 1);
    static IR::Ptr<IR::P4Program> parse(FILE *in, std::string_view sourceFile,
                                        unsigned sourceLine = 1);

    struct ParseResult {
        IR::Ptr<IR::P4Program> program = nullptr;
        std::vector<Util::Comment> comments;
    };

    /// Like parse(), but also returns the comments in source order.
    static ParseResult parseWithComments(std::istream &in, std::string_view sourceFile,
                                         unsigned sourceLine = 1);
    static ParseResult parseWithComments(FILE *in, std::string_view sourceFile,
                                         unsigned sourceLine = 1);

    /**
     * Parses a P4-16 annotation body.
     *
     * @param body  The unparsed annotation body.
     * @returns an AST node if parsing was successful, or null otherwise.
     */
    // Lists /////////////////////////////////////////////////////////////////
    static IR::Ptr<IR::Vector<IR::Expression>> parseExpressionList(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::IndexedVector<IR::NamedExpression>> parseKvList(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseConstantList(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseConstantOrStringLiteralList(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseStringLiteralList(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    // Singletons ////////////////////////////////////////////////////////////
    static IR::Ptr<IR::Expression> parseExpression(const Util::SourceInfo &srcInfo,
                                                   const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Constant> parseConstant(const Util::SourceInfo &srcInfo,
                                               const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Expression> parseConstantOrStringLiteral(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::StringLiteral> parseStringLiteral(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    // Pairs /////////////////////////////////////////////////////////////////
    static IR::Ptr<IR::Vector<IR::Expression>> parseExpressionPair(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseConstantPair(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseStringLiteralPair(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    // Triples ///////////////////////////////////////////////////////////////
    static IR::Ptr<IR::Vector<IR::Expression>> parseExpressionTriple(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseConstantTriple(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    static IR::Ptr<IR::Vector<IR::Expression>> parseStringLiteralTriple(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

    // P4Runtime Annotations /////////////////////////////////////////////////
    static IR::Ptr<IR::Vector<IR::Expression>> parseP4rtTranslationAnnotation(
        const Util::SourceInfo &srcInfo, const IR::Vector<IR::AnnotationToken> &body);

 protected:
    friend class P4::P4Lexer;
    friend class P4::P4Parser;

    /// Notify that the parser parsed a P4 `error` declaration.
    //  @return true if this is the first error declaration, false if it has
    //          been combined into a previous one (and should be elided)
    bool onReadErrorDeclaration(IR::Type_Error *error);

    /// Notify that the parser parsed a P4 `match_kind` declaration.
    //  @return true if this is the first match_kind declaration, false if it has
    //          been combined into a previous one (and should be elided)
    bool onReadMatchKindDeclaration(IR::Declaration_MatchKind *matchKind);

    ////////////////////////////////////////////////////////////////////////////
    // Shared state manipulated directly by the lexer and parser.
    ////////////////////////////////////////////////////////////////////////////

    void pushScope(IR::INamespace *ns);
    void popScope();
    void declareForwardExtern(cstring name);
    void addStatement(IR::StatOrDecl *stmt, const Util::SourceInfo &loc);
    void addState(const IR::ParserState *state, const Util::SourceInfo &srcInfo);

    template <typename T>
    T *currentScope() const {
        BUG_CHECK(!scopes.empty(), "No active parser scope");
        auto *rv = scopes.back()->to<T>();
        BUG_CHECK(rv != nullptr, "Unexpected scope type on parser stack");
        return rv;
    }

    SymbolKind lookupIdentifier(cstring name);
    void startAbsolutePath();
    void relativePathFromLastSymbol();
    void clearPath();

    /// The top-level object that makes up the P4 program (or program fragment)
    /// we're parsing.
    IR::MutablePtr<IR::Node> result = nullptr;

    /// A scratch buffer to hold the current string literal. (They're lexed
    /// incrementally, so we need to hold some state between tokens.)
    std::string stringLiteral;

    // flag to track when template args are expected, to adjust the precedence
    // of '<'
    bool template_args = false;

 private:
    P4ParserDriver();

    /// Only parseWithComments() asks the lexer to keep comments.
    std::optional<std::vector<Util::Comment>> comments;
    void onReadComment(std::string_view text, bool lineComment);

    /// Common functionality for parsing.
    bool parse(AbstractP4Lexer &lexer, std::string_view sourceFile, unsigned sourceLine = 1);

    /// Common functionality for parsing annotation bodies.
    template <typename T>
    IR::Ptr<T> parse(P4AnnotationLexer::Type type, const Util::SourceInfo &srcInfo,
                     const IR::Vector<IR::AnnotationToken> &body);

    /// All P4 `error` declarations are merged together in the node, which is
    /// lazily created the first time we see an `error` declaration. (This node
    /// is present in @declarations as well.)
    IR::Type_Error *allErrors = nullptr;

    /// All P4 `match_kind` declarations are merged together in the node, which
    /// is lazily created the first time we see a `match_kind` declaration. (This
    /// node is present in @declarations as well.)
    IR::Declaration_MatchKind *allMatchKinds = nullptr;
    struct PathContext {
        const IR::IDeclaration *previousDecl = nullptr;
        /// std::nullopt = lexical lookup up `scopes`
        /// nullptr      = empty namespace (failed dot-path lookup)
        /// non-null     = restricted lookup inside this namespace
        std::optional<const IR::INamespace *> lookupContext;
    } identifierContext;

    bool debugScopes = false;
    std::vector<IR::INamespace *> scopes;
    std::unordered_set<cstring> forwardExterns;

    void lookupInNamespace(const IR::INamespace *ns, cstring name,
                           std::vector<const IR::IDeclaration *> &out) const;
    void lookupDecls(cstring name, const std::optional<const IR::INamespace *> &ctx,
                     std::vector<const IR::IDeclaration *> &out) const;
    const IR::INamespace *resolveTypeNamespace(const IR::Type *type) const;
};

}  // namespace P4

#ifdef SUPPORT_P4_14
namespace P4::V1 {

class V1Lexer;
class V1Parser;

/// A ParserDriver that can parse P4-14 programs.
class V1ParserDriver final : public P4::AbstractParserDriver {
 public:
    /**
     * Parse a P4-14 program.
     *
     * @param in    The input source to read the program from.
     * @param sourceFile  The logical source filename. This doesn't have to be a
     *                    real filename, though it normally will be. This is
     *                    used for logging and to set the initial source
     *                    location.
     * @param sourceLine  The logical source line number. For programs parsed
     *                    from a file, this will normally be 1. This is used to
     *                    set the initial source location.
     * @returns a V1Program object if parsing was successful, or null otherwise.
     */

    static IR::Ptr<IR::V1Program> parse(std::istream &in, std::string_view sourceFile,
                                        unsigned sourceLine = 1);
    static IR::Ptr<IR::V1Program> parse(FILE *in, std::string_view sourceFile,
                                        unsigned sourceLine = 1);

 protected:
    friend class V1::V1Lexer;
    friend class V1::V1Parser;

    /**
     * The P4-14 parser performs constant folding to ensure that constant
     * expressions in the grammar actually produce IR::Constant values in the
     * resulting IR.
     *
     * @return an IR::Constant containing the value of @expr, if @expr is a
     * constant expression, or null otherwise.
     */
    IR::MutablePtr<IR::Constant> constantFold(IR::Expression *expr);

    /// @return a vector of IR::Expressions containing an IR::StringLiteral for
    /// name in @list.
    IR::Vector<IR::Expression> makeExpressionList(const IR::NameList *list);

    /// Clear the list of active pragmas.
    void clearPragmas();

    /// Add @pragma to the list of active pragmas.
    void addPragma(IR::MutablePtr<IR::Annotation> pragma);

    /// @return a IR::Vector containing the active pragmas, and clear the list.
    IR::Vector<IR::Annotation> takePragmasAsVector();

    ////////////////////////////////////////////////////////////////////////////
    // Shared state manipulated directly by the lexer and parser.
    ////////////////////////////////////////////////////////////////////////////

    /// The root of the IR tree we're constructing.
    IR::MutablePtr<IR::V1Program> global = nullptr;

 private:
    /// The currently active pragmas.
    IR::Vector<IR::Annotation> currentPragmas;

    V1ParserDriver();
};

}  // namespace P4::V1
#endif

#endif /* FRONTENDS_PARSERS_PARSERDRIVER_H_ */
