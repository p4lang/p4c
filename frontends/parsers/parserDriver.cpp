#include "parserDriver.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>

#include "absl/strings/escaping.h"
#include "absl/strings/str_format.h"
#include "frontends/common/constantFolding.h"
#include "frontends/common/options.h"
#include "frontends/parsers/p4/p4AnnotationLexer.hpp"
#include "frontends/parsers/p4/p4lexer.hpp"
#include "frontends/parsers/p4/p4parser.hpp"
#include "lib/compile_context.h"
#include "lib/error.h"
#include "lib/fdstream.h"

namespace P4 {

AbstractParserDriver::AbstractParserDriver() : sources(CompileContextStack::newInputSources()) {}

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

P4ParserDriver::P4ParserDriver() = default;
void P4ParserDriver::pushScope(IR::INamespace *ns) {
    CHECK_NULL(ns);
    if (debugScopes) fprintf(stderr, "ParserScope: pushing %s\n", ns->toString().c_str());
    LOG4("ParserScope: pushing " << ns);
    scopes.push_back(ns);
}

void P4ParserDriver::popScope(P4Parser::symbol_type &lookahead) {
    BUG_CHECK(!scopes.empty(), "Popping empty parser scope stack");
    if (debugScopes)
        fprintf(stderr, "ParserScope: popping %s\n", scopes.back()->toString().c_str());
    LOG4("ParserScope: popping " << scopes.back());
    scopes.pop_back();

    // if the lookahead symbol was looked up in the scope just ended, it may have been
    // classified based on a definition in that scope, which might be shadowing a definition
    // in an enclosing scope that should be used for further parsing.  So re-lookup and
    // reclassify if it has changed
    if (lookahead.kind() == P4Parser::symbol_kind::S_IDENTIFIER) {
        auto name = lookahead.value.as<cstring>();
        auto kind = lookupIdentifier(name);
        if (kind == SymbolKind::Type || kind == SymbolKind::TemplateType) {
            auto token = P4Parser::make_TYPE_IDENTIFIER(name, lookahead.location);
            lookahead.clear();
            lookahead.move(token);
            template_args = kind == SymbolKind::TemplateType;
        } else {
            template_args = kind == SymbolKind::TemplateIdentifier;
        }
    } else if (lookahead.kind() == P4Parser::symbol_kind::S_TYPE_IDENTIFIER) {
        auto name = lookahead.value.as<cstring>();
        auto kind = lookupIdentifier(name);
        if (kind == SymbolKind::Identifier || kind == SymbolKind::TemplateIdentifier) {
            auto token = P4Parser::make_IDENTIFIER(name, lookahead.location);
            lookahead.clear();
            lookahead.move(token);
            template_args = kind == SymbolKind::TemplateIdentifier;
        } else {
            template_args = kind == SymbolKind::TemplateType;
        }
    }
}

void P4ParserDriver::declareForwardExtern(cstring name) {
    LOG3("ParserScope: forward extern " << name);
    forwardExterns.insert(name);
}

void P4ParserDriver::addStatement(IR::StatOrDecl *stmt, const Util::SourceInfo &loc) {
    BUG_CHECK(!scopes.empty(), "No active scope for statement");
    if (auto *bs = scopes.back()->to<IR::BlockStatement>()) {
        bs->components.push_back(stmt);
        bs->components.srcInfo += loc;
    } else if (auto *ps = scopes.back()->to<IR::ParserState>()) {
        ps->components.push_back(stmt);
        ps->components.srcInfo += loc;
    } else if (auto *fs = scopes.back()->to<IR::ForStatement>()) {
        fs->init.push_back(stmt);
        fs->init.srcInfo += loc;
    } else {
        BUG("Unexpected scope %1% for statement", scopes.back());
    }
}

void P4ParserDriver::addState(const IR::ParserState *state, const Util::SourceInfo &srcInfo) {
    auto *p = currentScope<IR::P4Parser>();
    p->states.push_back(state);
    p->states.srcInfo += srcInfo;
}

void P4ParserDriver::startAbsolutePath() {
    if (!scopes.empty())
        identifierContext.lookupContext = scopes.front();
    else
        identifierContext.lookupContext = nullptr;
}

void P4ParserDriver::clearPath() {
    identifierContext.previousDecl = nullptr;
    identifierContext.lookupContext.reset();
}

const IR::INamespace *P4ParserDriver::resolveTypeNamespace(const IR::Type *type) const {
    for (int depth = 0; type != nullptr && depth < 16; ++depth) {
        if (auto *spec = type->to<IR::Type_Specialized>()) {
            type = spec->baseType;
            continue;
        }
        if (auto *tn = type->to<IR::Type_Name>()) {
            std::optional<const IR::INamespace *> ctx;
            if (tn->path->absolute) ctx = scopes.empty() ? nullptr : scopes.front();
            std::vector<const IR::IDeclaration *> found;
            lookupDecls(tn->path->name.name, ctx, found);
            const IR::IDeclaration *typeDecl = nullptr;
            for (const auto *d : found) {
                if (d->is<IR::Type>()) {
                    typeDecl = d;
                    break;
                }
            }
            if (!typeDecl) return nullptr;
            if (auto *td = typeDecl->to<IR::Type_Typedef>()) {
                type = td->type;
                continue;
            }
            return typeDecl->to<IR::INamespace>();
        }
        if (auto *td = type->to<IR::Type_Typedef>()) {
            type = td->type;
            continue;
        }
        return type->to<IR::INamespace>();
    }
    return nullptr;
}

void P4ParserDriver::relativePathFromLastSymbol() {
    const IR::IDeclaration *prev = identifierContext.previousDecl;
    if (!prev) {
        identifierContext.lookupContext = nullptr;
        return;
    }
    if (prev->is<IR::Type>()) {
        identifierContext.lookupContext = prev->to<IR::INamespace>();
        return;
    }
    const IR::Type *type = nullptr;
    if (auto *p = prev->to<IR::Parameter>())
        type = p->type;
    else if (auto *v = prev->to<IR::Declaration_Variable>())
        type = v->type;
    else if (auto *c = prev->to<IR::Declaration_Constant>())
        type = c->type;
    else if (auto *inst = prev->to<IR::Declaration_Instance>())
        type = inst->type;
    else if (auto *sf = prev->to<IR::StructField>())
        type = sf->type;
    else if (auto *m = prev->to<IR::Method>())
        type = m->type ? m->type->returnType : nullptr;
    else if (auto *f = prev->to<IR::Function>())
        type = f->type ? f->type->returnType : nullptr;

    identifierContext.lookupContext = resolveTypeNamespace(type);
}

void P4ParserDriver::lookupInNamespace(const IR::INamespace *ns, cstring name,
                                       std::vector<const IR::IDeclaration *> &out) const {
    if (!ns) return;

    if (auto *prog = ns->to<IR::P4Program>()) {
        for (const auto *obj : prog->objects) {
            if (auto *decl = obj->to<IR::IDeclaration>()) {
                if (decl->getName().name == name) out.push_back(decl);
                // Inline derived types inside `typedef struct S { ... } T;`
                if (auto *td = decl->to<IR::Type_Typedef>()) {
                    if (auto *inner = td->type->to<IR::Type_Declaration>()) {
                        if (inner->getName().name == name) out.push_back(inner);
                    }
                }
            }
        }
        return;
    }

    if (auto *ext = ns->to<IR::Type_Extern>()) {
        for (const auto *m : ext->methods) {
            // Skip constructors so repeated constructors still lex the extern name as
            // TYPE_IDENTIFIER
            if (m->type && m->type->returnType == nullptr) continue;
            if (m->name.name == name) out.push_back(m);
        }
        if (out.empty() && ext->typeParameters) {
            if (auto *tv = ext->typeParameters->getDeclByName(name)) out.push_back(tv);
        }
        return;
    }

    if (auto *simple = ns->to<IR::ISimpleNamespace>()) {
        if (auto *decl = simple->getDeclByName(name)) out.push_back(decl);
    }

    // Type_Parser and Type_Control only search typeParameters in getDeclByName()
    if (out.empty()) {
        if (auto *tp = ns->to<IR::Type_Parser>()) {
            if (tp->applyParams) {
                if (auto *decl = tp->applyParams->getDeclByName(name)) out.push_back(decl);
            }
        } else if (auto *tc = ns->to<IR::Type_Control>()) {
            if (tc->applyParams) {
                if (auto *decl = tc->applyParams->getDeclByName(name)) out.push_back(decl);
            }
        }
    }

    if (out.empty()) {
        if (auto *nested = ns->to<IR::INestedNamespace>()) {
            for (const auto *sub : nested->getNestedNamespaces()) {
                lookupInNamespace(sub, name, out);
                if (!out.empty()) break;
            }
        }
    }
}

void P4ParserDriver::lookupDecls(cstring name, const std::optional<const IR::INamespace *> &ctx,
                                 std::vector<const IR::IDeclaration *> &out) const {
    if (ctx.has_value()) {
        lookupInNamespace(*ctx, name, out);
        return;
    }
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        const IR::INamespace *ns = *it;
        if (auto *st = ns->to<IR::Type_StructLike>()) {
            // Inside a struct/header/union body, only type parameters are in lexical scope,
            // not fields (fields are only resolved via dot-qualified member access).
            if (st->typeParameters) {
                if (auto *tv = st->typeParameters->getDeclByName(name)) {
                    out.push_back(tv);
                    return;
                }
            }
        } else {
            lookupInNamespace(ns, name, out);
            if (!out.empty()) return;
        }
        // Container types currently being parsed are visible by name inside their own body
        if (auto *self = ns->to<IR::Type_Declaration>()) {
            if (self->getName().name == name) {
                out.push_back(self);
                return;
            }
        }
    }
}

P4ParserDriver::SymbolKind P4ParserDriver::lookupIdentifier(cstring name) {
    auto ctx = identifierContext.lookupContext;
    identifierContext.lookupContext.reset();

    std::vector<const IR::IDeclaration *> decls;
    lookupDecls(name, ctx, decls);

    identifierContext.previousDecl = decls.empty() ? nullptr : decls.front();

    if (decls.empty()) {
        // Forward-declared `extern Name;` lives at program scope
        bool checkGlobal = !ctx.has_value() || (!scopes.empty() && *ctx == scopes.front());
        if (checkGlobal && forwardExterns.count(name) != 0) return SymbolKind::Type;
        return SymbolKind::Identifier;
    }

    bool isType = false;
    bool isTemplate = false;
    for (const auto *d : decls) {
        if (d->is<IR::Type>()) isType = true;
        if (d->is<IR::Type_StructLike>()) {
            // Struct/header/header_union always allow '<' as template args
            isTemplate = true;
        } else if (auto *gen = d->to<IR::IMayBeGenericType>()) {
            if (gen->getTypeParameters() && !gen->getTypeParameters()->empty()) isTemplate = true;
        } else if (auto *m = d->to<IR::Method>()) {
            if (m->type && m->type->typeParameters && !m->type->typeParameters->empty())
                isTemplate = true;
        } else if (auto *f = d->to<IR::Function>()) {
            if (f->type && f->type->typeParameters && !f->type->typeParameters->empty())
                isTemplate = true;
        }
    }

    if (isType) return isTemplate ? SymbolKind::TemplateType : SymbolKind::Type;
    return isTemplate ? SymbolKind::TemplateIdentifier : SymbolKind::Identifier;
}

void P4ParserDriver::onReadComment(std::string_view text, bool lineComment) {
    if (!comments) return;
    if (!lineComment) text.remove_suffix(2);  // Drop the closing "*/".
    comments->emplace_back(yylloc, lineComment, cstring(text));
}

bool P4ParserDriver::parse(AbstractP4Lexer &lexer, std::string_view sourceFile,
                           unsigned sourceLine /* = 1 */) {
    // Create and configure the parser.
    P4Parser parser(*this, lexer);

#ifdef YYDEBUG
    if (const char *p = getenv("YYDEBUG")) parser.set_debug_level(atoi(p));
    debugScopes = parser.debug_level() != 0;
#endif

    // Provide an initial source location.
    // mapLine describes the line following a directive; here the first physical
    // line itself is sourceLine, without a preceding directive.
    sources->mapLine(sourceFile, sourceLine + 1);

    // Parse.
    if (parser.parse() != 0) return false;
    BUG_CHECK(scopes.empty(), "Namespace stack is not empty at the end of parsing");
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

/* static */ P4ParserDriver::ParseResult P4ParserDriver::parseWithComments(
    std::istream &in, std::string_view sourceFile, unsigned sourceLine /* = 1 */) {
    P4ParserDriver driver;
    driver.comments.emplace();
    P4Lexer lexer(in);
    if (!driver.parse(lexer, sourceFile, sourceLine)) return {};

    auto *program = driver.result->to<IR::P4Program>();
    BUG_CHECK(program, "parse result is not a program?");
    return {program, std::move(*driver.comments)};
}

/* static */ P4ParserDriver::ParseResult P4ParserDriver::parseWithComments(
    FILE *in, std::string_view sourceFile, unsigned sourceLine /* = 1 */) {
    FdStream inputStream(in);
    return parseWithComments(inputStream, sourceFile, sourceLine);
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
