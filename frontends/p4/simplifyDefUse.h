/*
 * Copyright 2016 VMware, Inc.
 * SPDX-FileCopyrightText: 2016 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_SIMPLIFYDEFUSE_H_
#define FRONTENDS_P4_SIMPLIFYDEFUSE_H_

#include "frontends/common/parser_options.h"
#include "frontends/p4/cloner.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "ir/ir.h"

namespace P4 {

class DoSimplifyDefUse : public Transform {
    ReferenceMap *refMap;
    TypeMap *typeMap;

    const IR::Node *process(const IR::Node *node);

 public:
    DoSimplifyDefUse(ReferenceMap *refMap, TypeMap *typeMap) : refMap(refMap), typeMap(typeMap) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        setName("DoSimplifyDefUse");
    }

    const IR::Node *postorder(IR::Function *function) override {
        if (!isInContext<IR::Declaration_Instance>())
            // not an abstract function implementation: these
            // are processed as part of the control body
            return process(function);
        return function;
    }
    const IR::Node *postorder(IR::P4Parser *parser) override { return process(parser); }
    const IR::Node *postorder(IR::P4Control *control) override { return process(control); }
};

/// The Cloner pass below may insert @hidden annotations
/// on empty control blocks and on blocks that only hold an exit; remove them
class RemoveHidden : public Transform {
    // Preorder, so a user-written @hidden block is checked before the
    // block the Cloner added inside it is unwrapped, and is kept as written.
    const IR::Node *preorder(IR::BlockStatement *stat) override {
        if (!stat->hasOnlyAnnotation(IR::Annotation::hiddenAnnotation)) return stat;
        if (stat->components.empty()) {
            // Lose the annotation.
            return new IR::BlockStatement(stat->srcInfo);
        }
        if (stat->components.size() == 1 && stat->components.at(0)->is<IR::ExitStatement>())
            return stat->components.at(0);
        return stat;
    }
};

class SimplifyDefUse : public PassManager {
    ReferenceMap refMap;

    class Cloner : public CloneExpressions {
     public:
        Cloner() { setName("Cloner"); }
        const IR::Node *postorder(IR::EmptyStatement *stat) override {
            // You cannot clone an empty statement, since
            // the visitor claims it's equal to the original one.
            // So we convert it to an empty block.
            return new IR::BlockStatement(stat->srcInfo);
        }
        const IR::Node *postorder(IR::BlockStatement *stat) override {
            // If the block statement is empty then we need to clone
            // it and add an new annotation to force it to be
            // different from the original one.
            if (stat->components.empty()) {
                // We are losing the original annotations, but hopefully these don't
                // matter on an empty block.
                auto result = new IR::BlockStatement(
                    stat->srcInfo, {new IR::Annotation(IR::Annotation::hiddenAnnotation, {})});
                LOG2("Cloning " << getOriginal()->id << " into " << result->id);
                return result;
            }
            // Ideally we'd like CloneExpressions::postorder(stat),
            // but that doesn't work.
            return Transform::postorder(stat);
        }
        const IR::Node *postorder(IR::ExitStatement *stat) override {
            // An exit statement cannot be cloned either, for the same reason
            // as an empty statement. Inlining the same control twice can make
            // two exits share one node, so wrap each one in its own block.
            return new IR::BlockStatement(
                stat->srcInfo, {new IR::Annotation(IR::Annotation::hiddenAnnotation, {})},
                {new IR::ExitStatement(stat->srcInfo)});
        }
    };

 public:
    explicit SimplifyDefUse(TypeMap *typeMap, TypeChecking *typeChecking = nullptr) {
        CHECK_NULL(typeMap);
#ifdef SUPPORT_P4_14
        refMap.setIsV1(P4CContext::get().options().isv1());
#endif

        // SimplifyDefUse needs the expression tree *not* to be a DAG,
        // because it keeps state in hash-maps indexed with PathExpressions.
        // This is achieved by Cloner.
        passes.push_back(new Cloner());
        if (!typeChecking) typeChecking = new TypeChecking(&refMap, typeMap);

        passes.push_back(new PassRepeated({typeChecking, new DoSimplifyDefUse(&refMap, typeMap)}));
        passes.push_back(new RemoveHidden());
        setName("SimplifyDefUse");
    }
};

}  // namespace P4

#endif /* FRONTENDS_P4_SIMPLIFYDEFUSE_H_ */
