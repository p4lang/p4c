/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */

#include "backends/p4fmt/syntaxRecovery.h"

#include <cctype>
#include <vector>

#include "backends/p4fmt/preprocessor.h"

namespace P4::P4Fmt {

namespace {

// Normalize only printer-generated whitespace. Comments and string literals
// are copied from the source and must never pass through this function.
std::string cleanWhitespace(std::string_view whitespace) {
    std::string result;
    for (char c : whitespace) {
        if (c == '\n') {
            while (!result.empty() &&
                   (result.back() == ' ' || result.back() == '\t' || result.back() == '\r')) {
                result.pop_back();
            }
        }
        result += c;
    }
    return result;
}

/// True for each token on a directive line. Those lines are kept like comments.
std::vector<bool> directiveTokens(const FormatTokens &source) {
    std::vector<bool> result(source.tokens.size());
    const auto directives = scanDirectives(source);
    size_t d = 0;
    for (size_t i = 0; i < source.tokens.size(); ++i) {
        while (d < directives.size() && directives[d].end <= source.tokens[i].begin) ++d;
        result[i] = d < directives.size() && source.tokens[i].begin >= directives[d].begin;
    }
    return result;
}

/// End of the C preprocessing number that starts at pos (C11 6.4.8).
size_t ppNumberEnd(std::string_view text, size_t pos) {
    for (++pos; pos < text.size(); ++pos) {
        const char c = text[pos];
        if ((c == 'e' || c == 'E' || c == 'p' || c == 'P') && pos + 1 < text.size() &&
            (text[pos + 1] == '+' || text[pos + 1] == '-')) {
            ++pos;
        } else if (std::isalnum(static_cast<unsigned char>(c)) == 0 && c != '_' && c != '.') {
            break;
        }
    }
    return pos;
}

bool isDigit(std::string_view text, size_t pos) {
    return pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos])) != 0;
}

/// Marks each token that continues a preprocessing number, and collects the numbers.
std::vector<bool> ppNumbers(const FormatTokens &source,
                            std::vector<std::string_view> *numbers = nullptr) {
    std::vector<bool> glued(source.tokens.size());
    const std::string_view text(source.logicalSource);
    size_t end = 0;
    for (size_t i = 0; i < source.tokens.size(); ++i) {
        const auto &token = source.tokens[i];
        if (token.kind != FormatTokens::Kind::Token) continue;
        const auto begin = token.logicalBegin;
        if (begin < end) {
            glued[i] = true;
        } else if (isDigit(text, begin) || (text[begin] == '.' && isDigit(text, begin + 1))) {
            end = ppNumberEnd(text, begin);
            if (numbers != nullptr) numbers->push_back(text.substr(begin, end - begin));
        }
    }
    return glued;
}

bool hasLineBreak(std::string_view text) {
    return text.find_first_of("\r\n") != std::string_view::npos;
}

/// cpp ends a quote at the line end, so it sees no macro names in the rest of this token's line.
bool leavesQuoteOpen(std::string_view text) {
    return text == "'" || (text.front() == '"' && hasLineBreak(text));
}

/// Everything but whitespace, in order: tokens, comments and directive lines.
std::vector<std::string_view> content(const FormatTokens &source) {
    std::vector<std::string_view> result;
    for (const auto &token : source.tokens) {
        if (token.kind != FormatTokens::Kind::Whitespace) result.push_back(source.spelling(token));
    }
    return result;
}

}  // namespace

std::optional<std::string_view> SyntaxRecovery::preservationReason(const FormatTokens &source) {
    if (!source.complete) return "unterminated string/comment or unsupported token";
    // Line splicing precedes comment recognition in the C preprocessor. Until
    // logical lines are modeled, preserve even splices inside comments/strings.
    // GCC and Clang also splice with spaces or tabs after the backslash, and before a lone CR.
    const std::string_view input(source.source);
    for (auto pos = input.find('\\'); pos != std::string_view::npos;
         pos = input.find('\\', pos + 1)) {
        const auto next = input.find_first_not_of(" \t\f\v", pos + 1);
        if (next != std::string_view::npos && (input[next] == '\n' || input[next] == '\r')) {
            return "line splicing is not supported";
        }
    }
    const auto directive = directiveTokens(source);
    for (size_t i = 0; i < source.tokens.size(); ++i) {
        const auto &token = source.tokens[i];
        if (token.kind != FormatTokens::Kind::Token) continue;
        const auto text = source.spelling(token);
        if (text == "__LINE__") return "__LINE__ changes when formatting moves lines";
        if (!directive[i] && (text == "#" || text == "##" || text == "\\")) {
            return "preprocessor syntax outside a directive line";
        }
    }
    // A directive inside a macro's arguments can change what the macro sees.
    for (size_t i = 0; i < source.tokens.size(); ++i) {
        bool sawDirective = false;
        if (!directive[i]) macroArgumentEnd(source, i, true, &sawDirective);
        if (sawDirective) return "directive inside possible macro arguments";
    }
    return std::nullopt;
}

std::optional<std::string> SyntaxRecovery::reconcile(const FormatTokens &source,
                                                     std::string_view formatted) {
    const FormatTokens proposal(formatted);
    if (preserveWholeFile(source) || preserveWholeFile(proposal)) return std::nullopt;
    const auto sourceDirective = directiveTokens(source);
    const auto proposalDirective = directiveTokens(proposal);
    const auto glued = ppNumbers(source);

    std::string result;
    size_t next = 0;
    size_t sourceEnd = 0;
    size_t proposalEnd = 0;
    bool hasComment = false;
    size_t argumentEnd = 0;
    bool openQuote = false;
    for (size_t index = 0; index < source.tokens.size(); ++index) {
        const auto &token = source.tokens[index];
        // A directive line is copied with the gap around it, like a comment.
        if (token.kind == FormatTokens::Kind::Comment || sourceDirective[index]) hasComment = true;
        if (token.kind != FormatTokens::Kind::Token || sourceDirective[index]) continue;

        bool printerDirective = false;
        while (next < proposal.tokens.size() &&
               (proposal.tokens[next].kind == FormatTokens::Kind::Whitespace ||
                proposalDirective[next])) {
            printerDirective = printerDirective || proposalDirective[next];
            ++next;
        }
        if (next == proposal.tokens.size()) return std::nullopt;
        const auto &replacement = proposal.tokens[next++];
        if (replacement.kind != FormatTokens::Kind::Token ||
            source.spelling(token) != proposal.spelling(replacement)) {
            return std::nullopt;
        }

        const auto gap = source.source.substr(sourceEnd, token.begin - sourceEnd);
        const auto printed = formatted.substr(proposalEnd, replacement.begin - proposalEnd);
        // The line ends here in both, so the printer may indent the next one.
        if (hasLineBreak(gap) && hasLineBreak(printed)) openQuote = false;
        if (hasComment || token.begin < argumentEnd || glued[index] || openQuote) {
            result += gap;
        } else if (printerDirective) {
            return std::nullopt;  // The printer added a directive the source does not have here.
        } else {
            result += cleanWhitespace(printed);
        }
        result += source.spelling(token);
        openQuote = leavesQuoteOpen(source.spelling(token)) || (openQuote && !hasLineBreak(gap));
        if (token.begin >= argumentEnd) {
            const bool afterArguments = argumentEnd != 0 && sourceEnd == argumentEnd;
            if (auto end = macroArgumentEnd(source, index, afterArguments)) argumentEnd = *end;
        }
        sourceEnd = token.end;
        proposalEnd = replacement.end;
        hasComment = false;
    }
    for (; next < proposal.tokens.size(); ++next) {
        if (proposal.tokens[next].kind != FormatTokens::Kind::Whitespace &&
            !proposalDirective[next]) {
            return std::nullopt;
        }
    }
    if (hasComment) {
        result += source.source.substr(sourceEnd);
    } else if (sourceEnd != 0) {
        result += '\n';
    }
    // Never lose or move a token, comment or directive, and never split or join a number.
    const FormatTokens output(result);
    std::vector<std::string_view> before;
    std::vector<std::string_view> after;
    ppNumbers(source, &before);
    ppNumbers(output, &after);
    if (content(source) != content(output) || before != after) return std::nullopt;
    return result;
}

}  // namespace P4::P4Fmt
