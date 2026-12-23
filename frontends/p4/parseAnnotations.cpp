// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "parseAnnotations.h"

namespace P4 {

ParseAnnotations::HandlerMap ParseAnnotations::standardHandlers() {
    return {
        // These annotations have empty bodies.
        PARSE_EMPTY(IR::Annotation::atomicAnnotation),
        PARSE_EMPTY(IR::Annotation::defaultOnlyAnnotation),
        PARSE_EMPTY(IR::Annotation::hiddenAnnotation),
        PARSE_EMPTY(IR::Annotation::likelyAnnotation),
        PARSE_EMPTY(IR::Annotation::noSideEffectsAnnotation),
        PARSE_EMPTY(IR::Annotation::optionalAnnotation),
        PARSE_EMPTY(IR::Annotation::pureAnnotation),
        PARSE_EMPTY(IR::Annotation::tableOnlyAnnotation),
        PARSE_EMPTY(IR::Annotation::unlikelyAnnotation),
        PARSE_EMPTY("disable_optimization"_cs),
        PARSE_EMPTY("unroll"_cs),
        PARSE_EMPTY("nounroll"_cs),

        // String arguments. These are allowed to contain concatenation which will be
        // constant-folded, so just parse them as expressions.
        PARSE(IR::Annotation::nameAnnotation, Expression),
        PARSE(IR::Annotation::deprecatedAnnotation, Expression),
        PARSE(IR::Annotation::noWarnAnnotation, Expression),

        // @length has an expression argument.
        PARSE(IR::Annotation::lengthAnnotation, Expression),

        // @pkginfo has a key-value list argument.
        PARSE_KV_LIST(IR::Annotation::pkginfoAnnotation),

        // @synchronous has a list of method names
        PARSE_EXPRESSION_LIST(IR::Annotation::synchronousAnnotation),
        // @field_list also has a list of expressions
        PARSE_EXPRESSION_LIST(IR::Annotation::fieldListAnnotation),

        // @match has an expression argument
        PARSE(IR::Annotation::matchAnnotation, Expression),

        // @command_line to add to the command line
        PARSE_STRING_LITERAL_LIST("command_line"_cs),
    };
}

bool ParseAnnotations::parseSkip(IR::Annotation *) { return false; }

bool ParseAnnotations::parseEmpty(IR::Annotation *annotation) {
    if (!annotation->getUnparsed().empty()) {
        ::P4::error(ErrorType::ERR_OVERLIMIT, "%1% should not have any arguments", annotation);
        return false;
    }

    annotation->body.emplace<IR::Annotation::ExpressionAnnotation>();

    return true;
}

bool ParseAnnotations::parseExpressionList(IR::Annotation *annotation) {
    const IR::Vector<IR::Expression> *parsed =
        P4::P4ParserDriver::parseExpressionList(annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }

    return parsed != nullptr;
}

bool ParseAnnotations::parseKvList(IR::Annotation *annotation) {
    const IR::IndexedVector<IR::NamedExpression> *parsed =
        P4::P4ParserDriver::parseKvList(annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }

    return parsed != nullptr;
}

bool ParseAnnotations::parseConstantList(IR::Annotation *annotation) {
    const IR::Vector<IR::Expression> *parsed =
        P4::P4ParserDriver::parseConstantList(annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }

    return parsed != nullptr;
}

bool ParseAnnotations::parseConstantOrStringLiteralList(IR::Annotation *annotation) {
    const IR::Vector<IR::Expression> *parsed = P4::P4ParserDriver::parseConstantOrStringLiteralList(
        annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }

    return parsed != nullptr;
}

bool ParseAnnotations::parseStringLiteralList(IR::Annotation *annotation) {
    const IR::Vector<IR::Expression> *parsed =
        P4::P4ParserDriver::parseStringLiteralList(annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }

    return parsed != nullptr;
}

bool ParseAnnotations::parseP4rtTranslationAnnotation(IR::Annotation *annotation) {
    const IR::Vector<IR::Expression> *parsed = P4::P4ParserDriver::parseP4rtTranslationAnnotation(
        annotation->srcInfo, annotation->getUnparsed());
    if (parsed != nullptr) {
        annotation->body = *parsed;
    }
    return parsed != nullptr;
}

bool ParseAnnotations::preorder(IR::Node *node) {
    // Parser and control declarations expose annotations owned by their type child.
    if (node->is<IR::P4Parser>() || node->is<IR::P4Control>()) return true;

    auto *annotated = node->to<IR::IAnnotated>();
    if (!annotated) return true;

    // Parse local @noWarn bodies before any local or descendant warnings.
    auto &annotations = annotated->getAnnotations();
    for (auto &annotation : annotations) {
        if (handlers.count(annotation->name.name)) visit(annotation);
    }
    for (auto &annotation : annotations) {
        if (!handlers.count(annotation->name.name)) visit(annotation);
    }
    return true;
}

void ParseAnnotations::postorder(IR::Annotation *annotation) {
    if (!annotation->needsParsing()) {
        if (errorRequireParse && annotation->structured && handlers.count(annotation->name.name))
            error(ErrorType::ERR_UNEXPECTED, "Expected a normal annotation: %1%", annotation);
        return;
    }

    cstring name = annotation->name.name;
    auto handler = handlers.find(name);
    if (handler == handlers.end()) {
        // Unknown annotation. Leave as is, but warn if desired.
        if (warnUnknown && warning_enabled(ErrorType::WARN_UNKNOWN) && warned.insert(name).second) {
            ::P4::warning(ErrorType::WARN_UNKNOWN, "Unknown annotation: %1%", annotation->name);
        }
        return;
    }

    handler->second(annotation);
}

}  // namespace P4
