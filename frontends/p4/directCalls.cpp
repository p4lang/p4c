// SPDX-FileCopyrightText: 2017 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "directCalls.h"

#include <cstring>

namespace P4 {

const IR::Node *InstantiateDirectCalls::postorder(IR::P4Parser *parser) {
    parser->parserLocals.append(insert);
    insert.clear();
    return parser;
}

const IR::Node *InstantiateDirectCalls::postorder(IR::P4Control *control) {
    control->controlLocals.append(insert);
    insert.clear();
    return control;
}

const IR::Node *InstantiateDirectCalls::postorder(IR::MethodCallExpression *expression) {
    // Identify type.apply(...) methods
    auto mem = expression->method->to<IR::Member>();
    if (mem == nullptr) return expression;
    auto tn = mem->expr->to<IR::TypeNameExpression>();
    if (tn == nullptr) return expression;

    const IR::Type_Name *tname;
    if (auto ts = tn->typeName->to<IR::Type_Specialized>()) {
        tname = ts->baseType;
    } else {
        tname = tn->typeName->to<IR::Type_Name>();
    }
    CHECK_NULL(tname);
    auto ref = getDeclaration(tname->path, true);
    if (!ref->is<IR::P4Control>() && !ref->is<IR::P4Parser>()) return expression;
    // The new instance is declared in the enclosing parser or control, after its
    // other local declarations. The spec only allows a direct call in a parser
    // state or in the apply block of a control, which is its `body` field.
    const Context *ctxt = nullptr;
    bool inApply = findContext<IR::P4Control>(ctxt) && ctxt->child_name != nullptr &&
                   strcmp(ctxt->child_name, "body") == 0;
    if (!inApply && !isInContext<IR::ParserState>()) {
        ::P4::error(ErrorType::ERR_INVALID,
                    "%s: a parser or control can only be invoked directly in a parser state or "
                    "in the apply block of a control",
                    expression);
        return expression;
    }

    auto name = nameGen.newName(tname->path->name + "_inst");
    LOG3("Inserting instance " << name);
    auto inst = new IR::Declaration_Instance(
        expression->srcInfo, IR::ID(name),
        {new IR::Annotation(IR::Annotation::nameAnnotation, tname->path->toString())},
        tn->typeName->clone(), new IR::Vector<IR::Argument>());
    insert.push_back(inst);

    auto path = new IR::PathExpression(expression->srcInfo,
                                       new IR::Path(IR::ID(expression->srcInfo, name)));
    expression->method = new IR::Member(path, mem->member);
    return expression;
}

}  // namespace P4
