// Copyright 2017 VMware, Inc.
// SPDX-FileCopyrightText: 2017 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "deprecated.h"

#include "typeMap.h"

namespace P4 {

void Deprecated::warnIfDeprecated(const IR::IAnnotated *annotated, const IR::Node *errorNode) {
    if (annotated == nullptr) return;
    const auto *anno = annotated->getAnnotation(IR::Annotation::deprecatedAnnotation);
    if (anno == nullptr) return;

    std::string message;
    for (const auto *a : anno->getExpr()) {
        if (const auto *str = a->to<IR::StringLiteral>()) message += str->value;
    }
    ::P4::warning(ErrorType::WARN_DEPRECATED, "%1%: '%2%' is deprecated. %3%", errorNode,
                  annotated->getNode(), message);
}

bool Deprecated::preorder(const IR::PathExpression *expression) {
    auto decl = getDeclaration(expression->path, true);
    warnIfDeprecated(decl->to<IR::IAnnotated>(), expression);
    return false;
}

bool Deprecated::preorder(const IR::Type_Name *name) {
    auto decl = getDeclaration(name->path, true);
    warnIfDeprecated(decl->to<IR::IAnnotated>(), name);
    return false;
}

bool DeprecatedFields::preorder(const IR::Member *member) {
    const auto *type = typeMap->getType(member->expr);
    // Keep visiting: an outer member over a header stack must not prune h.old.
    if (type == nullptr) return true;
    const auto *structType = type->to<IR::Type_StructLike>();
    if (structType == nullptr) return true;
    const auto *field = structType->getField(member->member);
    if (field != nullptr) Deprecated::warnIfDeprecated(field, member);
    return true;
}

}  // namespace P4
