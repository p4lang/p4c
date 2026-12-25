// Copyright 2017 VMware, Inc.
// SPDX-FileCopyrightText: 2017 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "setHeaders.h"

namespace P4 {

void DoSetHeaders::collectValidityTargets(const IR::Type *destType, const IR::Expression *src,
                                          FieldPath &path, ValidityTargets &targets) {
    auto structType = destType->to<IR::Type_StructLike>();
    if (structType == nullptr) return;

    auto list = src->to<IR::ListExpression>();
    auto si = src->to<IR::StructExpression>();
    if (list == nullptr && si == nullptr) return;

    if (structType->is<IR::Type_Header>()) {
        targets.push_back(path);
        return;
    }

    // Recurse on fields of structType in the same order as the aggregate expression.
    if (list != nullptr) {
        auto srcType = typeMap->getType(src, true);
        CHECK_NULL(srcType->to<IR::Type_BaseList>());
        auto it = list->components.begin();
        for (auto field : structType->fields) {
            path.push_back(field->name);
            collectValidityTargets(typeMap->getType(field), *it, path, targets);
            path.pop_back();
            ++it;
        }
        return;
    }

    CHECK_NULL(si);
    for (auto field : structType->fields) {
        auto srcMember = si->components.getDeclaration<IR::NamedExpression>(field->name);
        CHECK_NULL(srcMember);
        path.push_back(field->name);
        collectValidityTargets(typeMap->getType(field), srcMember->expression, path, targets);
        path.pop_back();
    }
}

IR::ID DoSetHeaders::createTemporary(Util::SourceInfo srcInfo, const IR::Type *type) {
    type = type->getP4Type();
    BUG_CHECK(type && !type->is<IR::Type_Dontcare>(), "Can't create don't-care temps");
    auto name = IR::ID(srcInfo, nameGen.newName("tmp"), nullptr);
    toInsert.push_back(new IR::Declaration_Variable(srcInfo, name, type));
    return name;
}

const IR::Expression *DoSetHeaders::preserveLvalueIndices(const IR::Expression *expression,
                                                          IR::Vector<IR::StatOrDecl> &before) {
    if (auto index = expression->to<IR::ArrayIndex>()) {
        auto left = preserveLvalueIndices(index->left, before);
        auto right = index->right;
        if (!right->is<IR::Constant>()) {
            auto srcInfo = right->srcInfo;
            auto indexType = typeMap->getType(right, true);
            auto name = createTemporary(srcInfo, indexType);
            auto tmp = new IR::PathExpression(srcInfo, new IR::Path(name));
            before.push_back(new IR::AssignmentStatement(srcInfo, tmp->clone(), right));
            right = tmp;
        }
        auto result = index->clone();
        result->left = left;
        result->right = right;
        return result;
    }

    if (auto member = expression->to<IR::Member>()) {
        auto result = member->clone();
        result->expr = preserveLvalueIndices(member->expr, before);
        return result;
    }

    // P4 header lvalues are rooted in paths and composed with Member/ArrayIndex.
    // Keep all other forms intact; the type checker rejects unsupported lvalues.
    return expression;
}

void DoSetHeaders::addDeclarations(IR::IndexedVector<IR::Declaration> &declarations) {
    declarations.append(toInsert);
    toInsert.clear();
}

const IR::Node *DoSetHeaders::postorder(IR::AssignmentStatement *statement) {
    auto destType = typeMap->getType(statement->left, true);
    ValidityTargets targets;
    FieldPath path;
    collectValidityTargets(destType, statement->right, path, targets);
    if (targets.empty()) return statement;

    IR::Vector<IR::StatOrDecl> before;
    auto destination = preserveLvalueIndices(statement->left, before);
    IR::IndexedVector<IR::StatOrDecl> result;
    result.append(before);
    result.push_back(
        new IR::AssignmentStatement(statement->srcInfo, destination, statement->right));

    for (const auto &target : targets) {
        const IR::Expression *header = destination;
        for (const auto &field : target) header = new IR::Member(header, field);
        auto srcInfo = header->srcInfo;
        if (!srcInfo) srcInfo = statement->right->srcInfo;
        auto method = new IR::Member(srcInfo, header, IR::Type_Header::setValid);
        auto call = new IR::MethodCallExpression(srcInfo, method, new IR::Vector<IR::Argument>());
        result.push_back(new IR::MethodCallStatement(srcInfo, call));
    }

    return new IR::BlockStatement(statement->srcInfo, result);
}

const IR::Node *DoSetHeaders::postorder(IR::Function *function) {
    if (toInsert.empty()) return function;
    auto body = new IR::BlockStatement(function->body->srcInfo, function->body->annotations);
    for (auto declaration : toInsert) body->push_back(declaration);
    for (auto component : function->body->components) body->push_back(component);
    function->body = body;
    toInsert.clear();
    return function;
}

const IR::Node *DoSetHeaders::postorder(IR::P4Parser *parser) {
    if (toInsert.empty()) return parser;
    addDeclarations(parser->parserLocals);
    return parser;
}

const IR::Node *DoSetHeaders::postorder(IR::P4Control *control) {
    if (toInsert.empty()) return control;
    addDeclarations(control->controlLocals);
    return control;
}

const IR::Node *DoSetHeaders::postorder(IR::P4Action *action) {
    if (toInsert.empty()) return action;
    auto body = new IR::BlockStatement(action->body->srcInfo, action->body->annotations);
    for (auto declaration : toInsert) body->push_back(declaration);
    for (auto component : action->body->components) body->push_back(component);
    action->body = body;
    toInsert.clear();
    return action;
}

Visitor::profile_t DoSetHeaders::init_apply(const IR::Node *node) {
    auto rv = Transform::init_apply(node);
    node->apply(nameGen);
    return rv;
}

void DoSetHeaders::end_apply(const IR::Node *) {
    BUG_CHECK(toInsert.empty(), "DoSetHeaders::end_apply orphaned declarations");
}

}  // namespace P4
