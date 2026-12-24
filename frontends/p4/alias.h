/*
 * Copyright 2019 VMware, Inc.
 * SPDX-FileCopyrightText: 2019 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_ALIAS_H_
#define FRONTENDS_P4_ALIAS_H_

/*
 * A simple conservative syntactic alias analysis.  Two things may
 * alias if they refer to objects with the same name.  This pass may
 * be run early in the front end, before enough information is present
 * (eg.  def-use information) to do a precise alias analysis.  Also,
 * this pass is safe only if the expressions compared for aliasing are
 * part of the *same statement*.
 */

#include <algorithm>
#include <compare>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

#include "frontends/common/resolveReferences/resolveReferences.h"
#include "ir/ir.h"
#include "lib/map.h"

namespace P4 {

using namespace literals;

/// This class represents the path to a location.
/// Given a struct S { bit a; bit b; } and a variable S x;
/// a path can be x.a, or just x.  An array index is represented as a
/// number (encoded as a string) or as "*", denoting an unknown index.
struct LocationPath : public IHasDbPrint {
    IR::Ptr<IR::IDeclaration> root;
    std::vector<cstring> path;

    explicit LocationPath(const IR::IDeclaration *root) : root(root) { CHECK_NULL(root); }

    std::weak_ordering operator<=>(const LocationPath &other) const {
        auto order = std::compare_three_way{}(std::to_address(root), std::to_address(other.root));
        if (order != 0) return order;
        return path <=> other.path;
    }

    LocationPath append(cstring suffix) const {
        auto result = *this;
        result.path.push_back(suffix);
        return result;
    }

    /// True if this path is a prefix of other or the other way around
    bool isPrefix(const LocationPath &other) const {
        // Due to the structure of the P4 language, two distinct
        // declarations can never alias.
        if (root != other.root) return false;
        size_t len = std::min(path.size(), other.path.size());
        for (size_t i = 0; i < len; i++) {
            if (path.at(i) == "*" || other.path.at(i) == "*") continue;
            if (path.at(i) != other.path.at(i)) return false;
        }
        return true;
    }

    void dbprint(std::ostream &out) const override {
        out << root->getName();
        for (auto p : path) out << "." << p;
    }
};

class SetOfLocations : public IHasDbPrint {
    std::set<LocationPath> paths;

 public:
    SetOfLocations() = default;
    explicit SetOfLocations(const IR::IDeclaration *root) { paths.emplace(root); }

    bool overlaps(const SetOfLocations &other) const {
        // Normally one of these sets has only one element, because
        // one of the two is a left-value, so this should be fast.
        for (const auto &s : paths) {
            for (const auto &so : other.paths) {
                if (s.isPrefix(so)) return true;
            }
        }
        return false;
    }

    void join(const SetOfLocations &other) { paths.insert(other.paths.begin(), other.paths.end()); }

    /// Append suffix to each location in the set
    SetOfLocations append(cstring suffix) const {
        SetOfLocations result;
        for (const auto &p : paths) result.paths.insert(p.append(suffix));
        return result;
    }

    void dbprint(std::ostream &out) const override {
        for (const auto &p : paths) out << p << std::endl;
    }
};

/// Computes the SetOfLocations read and written by an expression.
class ReadsWrites : public Inspector, public ResolutionContext {
    std::map<IR::Ptr<IR::Expression>, SetOfLocations> rw;

    const SetOfLocations &locations(const IR::Expression *expression) const {
        const auto *result = ::P4::getref(rw, expression);
        CHECK_NULL(result);
        return *result;
    }

 public:
    ReadsWrites() { setName("ReadsWrites"); }

    void postorder(const IR::Operation_Binary *expression) override {
        auto result = locations(expression->left);
        result.join(locations(expression->right));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::PathExpression *expression) override {
        rw.try_emplace(expression, getDeclaration(expression->path));
    }

    void postorder(const IR::Operation_Unary *expression) override {
        rw.emplace(expression, locations(expression->expr));
    }

    void postorder(const IR::Member *expression) override {
        rw.emplace(expression, locations(expression->expr).append(expression->member));
    }

    void postorder(const IR::ArrayIndex *expression) override {
        const auto &base = locations(expression->left);
        if (expression->right->is<IR::Constant>()) {
            int index = expression->right->to<IR::Constant>()->asInt();
            rw.emplace(expression, base.append(Util::toString(index)));
        } else {
            auto result = base.append("*"_cs);
            result.join(locations(expression->right));
            rw.emplace(expression, std::move(result));
        }
    }

    void postorder(const IR::Literal *expression) override { rw.try_emplace(expression); }

    void postorder(const IR::InvalidHeader *expression) override { rw.try_emplace(expression); }

    void postorder(const IR::InvalidHeaderUnion *expression) override {
        rw.try_emplace(expression);
    }

    void postorder(const IR::ArrayExpression *expression) override {
        SetOfLocations result;
        for (auto e : expression->components) result.join(locations(e));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::TypeNameExpression *expression) override {
        rw.try_emplace(expression);
    }

    void postorder(const IR::Operation_Ternary *expression) override {
        auto result = locations(expression->e0);
        result.join(locations(expression->e1));
        result.join(locations(expression->e2));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::AbstractSlice *expression) override {
        rw.emplace(expression, locations(expression->e0));
    }

    void postorder(const IR::MethodCallExpression *expression) override {
        auto result = locations(expression->method);
        for (auto a : *expression->arguments) result.join(locations(a->expression));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::ConstructorCallExpression *expression) override {
        SetOfLocations result;
        for (auto a : *expression->arguments) result.join(locations(a->expression));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::StructExpression *expression) override {
        SetOfLocations result;
        for (auto e : expression->components) result.join(locations(e->expression));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::ListExpression *expression) override {
        SetOfLocations result;
        for (auto e : expression->components) result.join(locations(e));
        rw.emplace(expression, std::move(result));
    }

    void postorder(const IR::DefaultExpression *expression) override { rw.try_emplace(expression); }

    const SetOfLocations &get(const IR::Expression *expression, const Visitor::Context *ctxt) {
        expression->apply(*this, ctxt);
        const auto &result = locations(expression);
        LOG3("SetOfLocations(" << expression << ")=" << result);
        return result;
    }

    bool mayAlias(const IR::Expression *left, const IR::Expression *right,
                  const Visitor::Context *ctxt) {
        const auto &llocs = get(left, ctxt);
        const auto &rlocs = get(right, ctxt);
        LOG3("Checking overlap between " << llocs << " and " << rlocs);
        return llocs.overlaps(rlocs);
    }
};

}  // namespace P4

#endif /* FRONTENDS_P4_ALIAS_H_ */
