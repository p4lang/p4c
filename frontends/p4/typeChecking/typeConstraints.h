/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_TYPECHECKING_TYPECONSTRAINTS_H_
#define FRONTENDS_P4_TYPECHECKING_TYPECONSTRAINTS_H_

#include <memory>
#include <utility>

#include "ir/ir.h"
#include "lib/castable.h"
#include "lib/error_helper.h"
#include "typeSubstitution.h"
#include "typeSubstitutionVisitor.h"
#include "typeUnification.h"

namespace P4 {

/// Creates a string that describes the values of current type variables
class Explain : public Inspector {
    absl::flat_hash_set<IR::Ptr<IR::Type_Var>, Util::Hash> explained;
    const TypeVariableSubstitution *subst;

 public:
    std::string explanation;
    explicit Explain(const TypeVariableSubstitution *subst) : subst(subst) { CHECK_NULL(subst); }
    profile_t init_apply(const IR::Node *node) override {
        explanation = "";
        return Inspector::init_apply(node);
    }
    void postorder(const IR::Type_Var *tv) override {
        auto [_, inserted] = explained.emplace(tv);
        if (!inserted)
            // Do not repeat explanations.
            return;
        auto val = subst->lookup(tv);
        if (!val) return;
        explanation += "Where '" + tv->toString() + "' is bound to '" + val->toString() + "'\n";
        Explain erec(subst);  // recursive explain variables in this substitution
        erec.setCalledBy(this);
        val->apply(erec);
        explanation += erec.explanation;
    }
};

class TypeConstraint : public IHasDbPrint, public ICastable {
    int id;  // for debugging
    static int crtid;
    /// The following are used when reporting errors.
    cstring errFormat;
    std::vector<IR::Ptr<IR::Node>> errArguments;

 private:
    bool reportErrorImpl(const TypeVariableSubstitution *subst, std::string message) const;

 protected:
    /// Constraint which produced this one.  May be nullptr.
    const TypeConstraint *derivedFrom = nullptr;
    /// Place in source code which originated the contraint.  May be nullptr.
    IR::Ptr<IR::Node> origin = nullptr;

    explicit TypeConstraint(const TypeConstraint *derivedFrom)
        : id(crtid++), derivedFrom(derivedFrom) {}
    explicit TypeConstraint(const IR::Node *origin) : id(crtid++), origin(origin) {}
    std::string explain(size_t index, Explain *explainer) const {
        auto node = errArguments.at(index);
        node->apply(*explainer);
        return explainer->explanation;
    }
    std::string localError(Explain *explainer) const;

 public:
    virtual ~TypeConstraint() = default;

    void setError(std::string_view format, std::initializer_list<const IR::Node *> nodes) {
        errFormat = cstring(format);
        for (const auto *n : nodes) errArguments.push_back(n);
    }
    template <typename... Args>
    // Always return false.
    bool reportError(const TypeVariableSubstitution *subst, const char *format,
                     Args &&...args) const {
        /// The Constraints actually form a stack and the error message is
        /// composed in reverse order, from bottom to top.  The top of the stack
        /// has no 'derivedFrom' field, and it contains the actual source
        /// position where the analysis started.
        return reportErrorImpl(
            subst, "  ---- Actual error:\n" +
                       ::P4::error_helper(format, std::forward<Args>(args)...).toString());
    }
    // Default error message; returns 'false'
    virtual bool reportError(const TypeVariableSubstitution *subst) const = 0;

    DECLARE_TYPEINFO(TypeConstraint);
};

/// Base class for EqualityConstraint and CanBeImplicitlyCastConstraint
class BinaryConstraint : public TypeConstraint {
 public:
    IR::Ptr<IR::Type> left;
    IR::Ptr<IR::Type> right;

 protected:
    BinaryConstraint(const IR::Type *left, const IR::Type *right, const TypeConstraint *derivedFrom)
        : TypeConstraint(derivedFrom), left(left), right(right) {
        validate();
    }
    BinaryConstraint(const IR::Type *left, const IR::Type *right, const IR::Node *origin)
        : TypeConstraint(origin), left(left), right(right) {
        validate();
    }
    void validate() const {
        CHECK_NULL(left);
        CHECK_NULL(right);
        if (left->is<IR::Type_Name>() || right->is<IR::Type_Name>())
            BUG("type names should not appear in unification: %1% and %2%", left, right);
    }

 public:
    virtual std::unique_ptr<BinaryConstraint> create(const IR::Type *left,
                                                     const IR::Type *right) const = 0;

    DECLARE_TYPEINFO(BinaryConstraint, TypeConstraint);
};

/// Requires two types to be equal.
class EqualityConstraint : public BinaryConstraint {
 public:
    EqualityConstraint(const IR::Type *left, const IR::Type *right,
                       const TypeConstraint *derivedFrom)
        : BinaryConstraint(left, right, derivedFrom) {}
    EqualityConstraint(const IR::Type *left, const IR::Type *right, const IR::Node *origin)
        : BinaryConstraint(left, right, origin) {}
    void dbprint(std::ostream &out) const override {
        out << "Constraint:" << dbp(left) << " == " << dbp(right);
    }
    using TypeConstraint::reportError;
    bool reportError(const TypeVariableSubstitution *subst) const override {
        return reportError(subst, "Cannot unify type '%1%' with type '%2%'", right, left);
    }
    std::unique_ptr<BinaryConstraint> create(const IR::Type *left,
                                             const IR::Type *right) const override {
        return std::make_unique<EqualityConstraint>(left, right, this);
    }

    DECLARE_TYPEINFO(EqualityConstraint, BinaryConstraint);
};

/// The right type can be implicitly cast to the left type.
class CanBeImplicitlyCastConstraint : public BinaryConstraint {
 public:
    CanBeImplicitlyCastConstraint(const IR::Type *left, const IR::Type *right,
                                  const TypeConstraint *derivedFrom)
        : BinaryConstraint(left, right, derivedFrom) {}
    CanBeImplicitlyCastConstraint(const IR::Type *left, const IR::Type *right,
                                  const IR::Node *origin)
        : BinaryConstraint(left, right, origin) {}
    void dbprint(std::ostream &out) const override {
        out << "Constraint:" << dbp(left) << " := " << dbp(right);
    }
    using TypeConstraint::reportError;
    bool reportError(const TypeVariableSubstitution *subst) const override {
        return reportError(subst, "Cannot cast implicitly type '%1%' to type '%2%'", right, left);
    }
    std::unique_ptr<BinaryConstraint> create(const IR::Type *left,
                                             const IR::Type *right) const override {
        return std::make_unique<CanBeImplicitlyCastConstraint>(left, right, this);
    }

    DECLARE_TYPEINFO(CanBeImplicitlyCastConstraint, BinaryConstraint);
};

// A list of equality constraints on types.
class TypeConstraints final : public IHasDbPrint {
 private:
    /*
     * Not all type variables that appear in unification can be bound:
     * only the ones in this set can be.
     *
     * Consider this example:
     *
     * extern void f(in bit x);
     * control p<T>(T data) { f(data); }
     *
     * This example should not typecheck: because T cannot be constrained in the invocation of f.
     * While typechecking the f(data) call, T is not a type variable that can be unified.
     */
    absl::flat_hash_set<IR::Ptr<IR::ITypeVar>, Util::Hash> unifiableTypeVariables;
    std::vector<const BinaryConstraint *> constraints;
    // Error reports follow derivedFrom links even after the solver has
    // removed the parent constraint from the worklist.
    std::vector<std::unique_ptr<BinaryConstraint>> ownedConstraints;
    TypeUnification unification;
    const TypeVariableSubstitution *definedVariables;
    /// Keeps track of the values of all variables.
    std::unique_ptr<TypeVariableSubstitution> currentSubstitution;

 public:
    TypeVariableSubstitutionVisitor replaceVariables;

    TypeConstraints(const TypeVariableSubstitution *definedVariables, const P4::TypeMap *typeMap)
        : unification(this, typeMap),
          definedVariables(definedVariables),
          replaceVariables(definedVariables) {}
    // Mark this variable as being free.
    void addUnifiableTypeVariable(const IR::ITypeVar *typeVariable) {
        LOG3("Adding unifiable type variable " << typeVariable);
        unifiableTypeVariables.insert(typeVariable);
    }

    /// True if type is a type variable that can be unified.
    /// A variable is unifiable if it is marked so and it not already
    /// part of definedVariables.
    bool isUnifiableTypeVariable(const IR::Type *type);
    const BinaryConstraint *retain(std::unique_ptr<BinaryConstraint> constraint) {
        return ownedConstraints.emplace_back(std::move(constraint)).get();
    }
    void add(std::unique_ptr<BinaryConstraint> constraint) {
        LOG3("Adding constraint " << constraint.get());
        constraints.push_back(retain(std::move(constraint)));
    }
    void addEqualityConstraint(const IR::Node *source, const IR::Type *left, const IR::Type *right);
    void addImplicitCastConstraint(const IR::Node *source, const IR::Type *left,
                                   const IR::Type *right);
    /*
     * Solve the specified constraint.
     * @param subst      Variable substitution which is updated with new constraints.
     * @param constraint Constraint to solve.
     * @return           True on success.  Does not report error on failure.
     */
    bool solve(const BinaryConstraint *constraint);
    std::unique_ptr<TypeVariableSubstitution> solve();
    void dbprint(std::ostream &out) const;
    const TypeVariableSubstitution *getCurrentSubstitution() const {
        return currentSubstitution.get();
    }
};
}  // namespace P4

#endif /* FRONTENDS_P4_TYPECHECKING_TYPECONSTRAINTS_H_ */
