/*
 * Copyright 2016 VMware, Inc.
 * SPDX-FileCopyrightText: 2016 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_REMOVEPARAMETERS_H_
#define FRONTENDS_P4_REMOVEPARAMETERS_H_

#include "frontends/common/resolveReferences/resolveReferences.h"
#include "frontends/p4/parameterSubstitution.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "frontends/p4/typeMap.h"
#include "ir/ir.h"

namespace P4 {

/**
 * For each action that is invoked keep the list of arguments that
 * it's called with. There must be only one call of each action;
 * this is done by LocalizeActions.
 */
class ActionInvocation {
    std::map<const IR::P4Action *, const IR::MethodCallExpression *> invocations;
    std::set<const IR::P4Action *> all;  // for these actions remove all parameters
    std::set<const IR::MethodCallExpression *> calls;
    /// the arguments to keep in calls such as the default action, if some must be removed
    std::map<const IR::MethodCallExpression *, const IR::Vector<IR::Argument> *> defaultActions;

 public:
    void bind(const IR::P4Action *action, const IR::MethodCallExpression *invocation,
              bool allParams) {
        CHECK_NULL(action);
        BUG_CHECK(invocations.find(action) == invocations.end(), "%1%: action called twice",
                  action);
        invocations.emplace(action, invocation);
        if (allParams) all.emplace(action);
        calls.emplace(invocation);
    }
    void bindDefaultAction(const IR::P4Action *action,
                           const IR::MethodCallExpression *defaultInvocation) {
        // We must have a binding for this action already.
        auto actionCallInvocation = ::P4::get(invocations, action);
        CHECK_NULL(actionCallInvocation);
        if (actionCallInvocation->arguments->empty()) return;
        // We must remove all arguments which are bound in the action list. The action
        // only keeps the parameters without a direction, so keep their arguments.
        // Named arguments can be in any order.
        ParameterSubstitution substitution;
        substitution.populate(action->parameters, defaultInvocation->arguments);
        auto toKeep = new IR::Vector<IR::Argument>();
        for (auto param : action->parameters->parameters) {
            if (param->direction != IR::Direction::None) continue;
            if (auto arg = substitution.lookup(param)) toKeep->push_back(arg);
        }
        defaultActions.emplace(defaultInvocation, toKeep);
    }
    const IR::MethodCallExpression *get(const IR::P4Action *action) const {
        return ::P4::get(invocations, action);
    }
    bool removeAllParameters(const IR::P4Action *action) const {
        return all.find(action) != all.end();
    }
    bool isCall(const IR::MethodCallExpression *expression) const {
        return calls.find(expression) != calls.end();
    }
    /// @return nullptr if there are no arguments to remove from @p defaultCall.
    const IR::Vector<IR::Argument> *argsToKeep(const IR::MethodCallExpression *defaultCall) const {
        return ::P4::get(defaultActions, defaultCall);
    }
};

class FindActionParameters : public Inspector, public ResolutionContext {
    TypeMap *typeMap;
    ActionInvocation *invocations;
    /// Action calls in the current table outside of its action list, such as the
    /// default_action. They are bound when the whole table has been visited,
    /// because the action list does not have to be the first property.
    std::vector<std::pair<const IR::P4Action *, const IR::MethodCallExpression *>> tableCalls;

 public:
    FindActionParameters(TypeMap *typeMap, ActionInvocation *invocations)
        : typeMap(typeMap), invocations(invocations) {
        CHECK_NULL(invocations);
        CHECK_NULL(typeMap);
        setName("FindActionParameters");
    }

    void postorder(const IR::ActionListElement *element) override;
    void postorder(const IR::MethodCallExpression *expression) override;
    void postorder(const IR::P4Table *table) override;
};

/**
 * Removes parameters of an action which are in/inout/out.
 *
 * \code{.cpp}
 * control c(inout bit<32> x) {
 *    action a(in bit<32> arg) { x = arg; }
 *    table t() { actions = { a(10); } }
 *    apply { ... } }
 * \endcode
 *
 * is converted to
 *
 * \code{.cpp}
 * control c(inout bit<32> x) {
 *    bit<32> arg;
 *    action a() { arg = 10; x = arg; }
 *    table t() { actions = { a; } }
 *    apply { ... } }
 * \endcode
 *
 * @pre This pass requires each action to have a single caller.
 *      It must run after the LocalizeActions pass, which
 *      in turn must be run after actions inlining.
 *      It also run after UniqueParameters pass.
 * @post in/inout/out parameters of an action are removed.
 */
class DoRemoveActionParameters : public Transform {
    ActionInvocation *invocations;
    TypeMap *typeMap;
    MinimalNameGenerator *nameGen;

 public:
    DoRemoveActionParameters(ActionInvocation *invocations, TypeMap *typeMap,
                             MinimalNameGenerator *nameGen)
        : invocations(invocations), typeMap(typeMap), nameGen(nameGen) {
        CHECK_NULL(invocations);
        CHECK_NULL(typeMap);
        CHECK_NULL(nameGen);
        setName("DoRemoveActionParameters");
    }

    const IR::Node *postorder(IR::P4Action *table) override;
    const IR::Node *postorder(IR::ActionListElement *element) override;
    const IR::Node *postorder(IR::MethodCallExpression *expression) override;
    ActionInvocation *getInvocations() { return invocations; }
};

class RemoveActionParameters : public PassManager {
 public:
    explicit RemoveActionParameters(TypeMap *typeMap, TypeChecking *typeChecking = nullptr);
};

}  // namespace P4

#endif /* FRONTENDS_P4_REMOVEPARAMETERS_H_ */
