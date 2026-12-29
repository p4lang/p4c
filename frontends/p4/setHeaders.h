/*
 * Copyright 2017 VMware, Inc.
 * SPDX-FileCopyrightText: 2017 VMware, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FRONTENDS_P4_SETHEADERS_H_
#define FRONTENDS_P4_SETHEADERS_H_

#include "frontends/common/resolveReferences/resolveReferences.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "ir/ir.h"

namespace P4 {
/**
Assigning a list expression to a header should also
set the header validity bit.  For example, given:

header H { ... };
struct S { H h; }
S s;

The following fragment:

s = { { 1, 2 } };

is converted to:

s = { { 1, 2 } };
s.h.setValid();

@pre This pass should be run after RemoveInitializers - it only looks
at assignment statements.  It should also run after
SideEffectOrdering, because that pass inserts temporaries for the case
of tuples passed as arguments to functions expecting headers, reducing
them to assignments.  Dynamic array indices in eligible destinations are
saved before the assignment so validity calls target the same destination.
*/
class DoSetHeaders final : public Transform {
    TypeMap *typeMap;
    MinimalNameGenerator nameGen;
    IR::IndexedVector<IR::Declaration> toInsert;

    using FieldPath = std::vector<IR::ID>;
    using ValidityTargets = std::vector<FieldPath>;

    void collectValidityTargets(const IR::Type *destType, const IR::Expression *src,
                                FieldPath &path, ValidityTargets &targets);
    const IR::Expression *preserveLvalueIndices(const IR::Expression *expression,
                                                IR::Vector<IR::StatOrDecl> &before);
    IR::ID createTemporary(Util::SourceInfo srcInfo, const IR::Type *type);
    void addDeclarations(IR::IndexedVector<IR::Declaration> &declarations);

 public:
    explicit DoSetHeaders(TypeMap *typeMap) : typeMap(typeMap) {
        CHECK_NULL(typeMap);
        setName("DoSetHeaders");
    }
    const IR::Node *postorder(IR::AssignmentStatement *assign) override;
    const IR::Node *postorder(IR::Function *function) override;
    const IR::Node *postorder(IR::P4Parser *parser) override;
    const IR::Node *postorder(IR::P4Control *control) override;
    const IR::Node *postorder(IR::P4Action *action) override;
    profile_t init_apply(const IR::Node *node) override;
    void end_apply(const IR::Node *) override;
};

class SetHeaders final : public PassManager {
 public:
    explicit SetHeaders(TypeMap *typeMap) {
        passes.push_back(new P4::TypeChecking(nullptr, typeMap));
        passes.push_back(new P4::DoSetHeaders(typeMap));
        passes.push_back(new P4::ClearTypeMap(typeMap));
        passes.push_back(new P4::TypeChecking(nullptr, typeMap));
        setName("SetHeaders");
    }
};

}  // namespace P4

#endif /* FRONTENDS_P4_SETHEADERS_H_ */
