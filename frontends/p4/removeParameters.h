/*
 * Copyright 2016 VMware, Inc.
 * SPDX-FileCopyrightText: 2016 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_REMOVEPARAMETERS_H_
#define FRONTENDS_P4_REMOVEPARAMETERS_H_

#include "frontends/common/resolveReferences/resolveReferences.h"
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
    /// how many arguments to remove from each default action
    std::map<const IR::MethodCallExpression *, unsigned> defaultActions;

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
        // We must remove all arguments which are bound in the action list.
        unsigned boundArgs = actionCallInvocation->arguments->size();
        defaultActions.emplace(defaultInvocation, boundArgs);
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
    unsigned argsToRemove(const IR::MethodCallExpression *defaultCall) const {
        if (defaultActions.find(defaultCall) == defaultActions.end()) return 0;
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

/**
 * Checks the action calls in target-specific table properties, for example
 *
 * \code{.cpp}
 *    table t {
 *        actions = { a(1); }
 *        psa_empty_group_action = a(2, port);  // error, must be a(1, port)
 *    }
 * \endcode
 *
 * RemoveActionParameters uses the arguments that the action list binds and removes
 * the corresponding arguments from these calls, so they must be the same.
 * TypeInference does the same check for default_action and the entries.
 *
 * @pre This pass must run after the first TypeInference, which inserts casts, and
 *      before passes that change identical arguments in different ways, such as
 *      DefaultArguments and RemoveDontcareArgs.
 */
class CheckBoundActionArguments : public Inspector, public ResolutionContext {
    const TypeMap *typeMap;

    void checkCall(const IR::ActionList *actions, const IR::MethodCallExpression *call);

 public:
    explicit CheckBoundActionArguments(const TypeMap *typeMap) : typeMap(typeMap) {
        CHECK_NULL(typeMap);
        setName("CheckBoundActionArguments");
    }
    bool preorder(const IR::P4Table *table) override;
};

class RemoveActionParameters : public PassManager {
 public:
    explicit RemoveActionParameters(TypeMap *typeMap, TypeChecking *typeChecking = nullptr);
};

}  // namespace P4

#endif /* FRONTENDS_P4_REMOVEPARAMETERS_H_ */
