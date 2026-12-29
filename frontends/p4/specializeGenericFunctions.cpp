// Copyright 2020 VMware, Inc.
// SPDX-FileCopyrightText: 2020 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "specializeGenericFunctions.h"

#include "frontends/p4/methodInstance.h"
#include "frontends/p4/typeChecking/typeSubstitutionVisitor.h"

namespace P4 {

namespace {

class ContainsUnboundType : public Inspector {
    bool found = false;

 public:
    bool preorder(const IR::Type *type) override {
        if (type->is<IR::ITypeVar>()) found = true;
        return !found;
    }
    bool preorder(const IR::Type_SpecializedCanonical *type) override {
        // The generic base declaration still has type parameters; only the
        // specialization's arguments determine whether this type is concrete.
        visit(type->arguments);
        return false;
    }
    bool preorder(const IR::Type_Extern *type) override {
        // Type parameters of an extern's methods are not free in the extern type.
        found = found || (type->typeParameters && !type->typeParameters->empty());
        return false;
    }
    static bool inspect(const IR::Type *type) {
        ContainsUnboundType visitor;
        type->apply(visitor);
        return visitor.found;
    }
};

}  // namespace

Visitor::profile_t FindFunctionSpecializations::init_apply(const IR::Node *node) {
    auto rv = Inspector::init_apply(node);
    node->apply(nameGen);

    return rv;
}

bool FindFunctionSpecializations::preorder(const IR::MethodCallExpression *mce) {
    // Keep visiting arguments even when the outer call cannot be specialized.
    if (mce->typeArguments->empty()) return true;
    for (auto arg : *mce->typeArguments) {
        auto type = specMap->typeMap->getTypeType(arg, true);
        if (ContainsUnboundType::inspect(type)) return true;
    }

    auto mi = MethodInstance::resolve(mce, this, specMap->typeMap);
    auto func = mi->to<FunctionCall>();
    if (!func) return true;

    // Generated functions are top-level declarations, including when a call
    // appears inside an extern initializer or an action.
    const auto *context = getContext();
    while (context && context->parent && !context->parent->node->is<IR::P4Program>()) {
        context = context->parent;
    }
    BUG_CHECK(context && context->parent, "No enclosing program declaration for %1%", mce);
    LOG3("Will specialize " << mce);
    specMap->add(mce, func->function, context->node, &nameGen);
    return true;
}

const IR::Node *SpecializeFunctions::insert(const IR::Node *before) {
    auto specs = specMap->getInsertions(getOriginal());
    if (specs == nullptr) return before;
    LOG2(specs->size() << " instantiations before " << dbp(before));
    specs->push_back(before);
    return specs;
}

const IR::Node *SpecializeFunctions::postorder(IR::Function *function) {
    for (auto it : specMap->map) {
        if (it.second->original == getOriginal()) {
            auto methodCall = it.first;
            TypeVariableSubstitution ts;
            ts.setBindings(function, function->type->typeParameters, methodCall->typeArguments);
            TypeSubstitutionVisitor tsv(specMap->typeMap, &ts);
            tsv.setCalledBy(this);
            LOG3("Substitution " << ts);
            auto specialized = function->apply(tsv)->to<IR::Function>();
            auto renamed =
                new IR::Function(specialized->srcInfo, it.second->name, specialized->annotations,
                                 specialized->type, specialized->body);
            it.second->specialized = renamed;
            LOG3("Specializing " << function << " as " << renamed);
        }
    }
    // Insert after visiting the function so its original identity is retained
    // while building specializations of its body.
    return insert(function);
}

const IR::Node *SpecializeFunctions::postorder(IR::MethodCallExpression *mce) {
    if (auto fs = specMap->get(getOriginal<IR::MethodCallExpression>())) {
        LOG3("Substituting call to " << mce->method << " with " << fs->name);
        mce->method = new IR::PathExpression(new IR::Path(mce->srcInfo, fs->name));
        mce->typeArguments = new IR::Vector<IR::Type>();
    }
    return mce;
}

}  // namespace P4
