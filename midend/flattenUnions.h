/*
 * Copyright 2022 Intel Corp.
 * SPDX-FileCopyrightText: 2022 Intel Corp.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MIDEND_FLATTENUNIONS_H_
#define MIDEND_FLATTENUNIONS_H_

#include <set>

#include "./frontends/p4/parserControlFlow.h"
#include "./frontends/p4/simplifyDefUse.h"
#include "./frontends/p4/unusedDeclarations.h"
#include "frontends/p4/typeChecking/typeChecker.h"
#include "ir/ir.h"
namespace P4 {

/**
 * Flatten header union into its individual element. All occurrences of the header union
 * variables are replaced by the new header type variables.
 * For ex:
 * header_union U {
 *     Hdr1 h1;
 *     Hdr2 h2;
 * }
 *
 * struct Headers {
 *     Hdr1 h1;
 *     U u;
 * }
 *
 * is replaced by
 * struct  Headers {
 *     Hdr1 h1;
 *     Hdr1 u_h1;
 *     Hdr2 u_h2;
 * }
 */
class DoFlattenHeaderUnion : public Transform {
 protected:
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;
    bool flattenStacks;
    std::set<int> retainedUnionStackTemps;
    // A field name is only unique within its declaring struct.
    std::map<std::pair<cstring, cstring>, std::map<cstring, cstring>> structReplacementMap;
    std::map<cstring, std::map<cstring, cstring>> replacementMap;
    // Replacement map needed to add element-wise header declaration in right context
    std::map<IR::Declaration_Variable *, IR::IndexedVector<IR::Declaration>> replaceDVMap;

 public:
    DoFlattenHeaderUnion(P4::ReferenceMap *refMap, P4::TypeMap *typeMap, bool flattenStacks)
        : refMap(refMap), typeMap(typeMap), flattenStacks(flattenStacks) {}
    const IR::Node *preorder(IR::P4Program *program) override;
    const IR::Node *postorder(IR::Type_Struct *sf) override;
    const IR::Node *postorder(IR::Declaration_Variable *dv) override;
    const IR::Node *postorder(IR::Member *m) override;
    const IR::Node *postorder(IR::P4Parser *parser) override;
    const IR::Node *postorder(IR::P4Control *control) override;
    const IR::Node *postorder(IR::P4Action *action) override;
    bool hasHeaderUnionField(IR::Type_Struct *s);
};

/**
 * Flatten header union stack variabls into its individual elements. All occurrences of the header
 * union stack variables are replaced by the elements in the stack.
 * For ex:
 * header_union U {
 *     Hdr1 h1;
 *     Hdr2 h2;
 * }
 *
 * struct Headers {
 *     Hdr1 h1;
 *     U[2] u;
 * }
 *
 * is replaced by
 * struct  Headers {
 *     Hdr1 h1;
 *     U u0;
 *     U u1;
 * }
 * References to u[0] are replaced by u0. Likewise for all stack elements.
 *
 * This pass assumes that HSIndexSimplifier, ParsersUnroll passes are run before this and all
 * indices for header union stack variables are constants.
 *
 */
class DoFlattenHeaderUnionStack : public DoFlattenHeaderUnion {
    std::map<std::pair<cstring, cstring>, std::vector<cstring>> stackFieldMap;
    std::map<cstring, std::vector<cstring>> stackMap;

 public:
    DoFlattenHeaderUnionStack(P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : DoFlattenHeaderUnion(refMap, typeMap, true) {
        setName("DoFlattenHeaderUnionStack");
    }
    const IR::Node *postorder(IR::Type_Struct *sf) override;
    const IR::Node *postorder(IR::ArrayIndex *e) override;
    const IR::Node *postorder(IR::Declaration_Variable *dv) override;
    bool hasHeaderUnionStackField(IR::Type_Struct *s);
};

/** This pass lowers header-union validity operations before flattening. Assignments,
 * setValid()/setInvalid(), and extract() operations targeting unions that remain union-typed are
 * left unchanged; isValid() calls are still expanded into member checks.
 * 1) On assignment to a member header of a flattened header union, it is set to Valid and other
 *    elements of the header union are set to Invalid.
 *   a)  U u;                         | if (my_h1.isValid()) {
 *       H1 my_h1 = { 8w0 };          |     u_h1.setValid();
 *       u.h1 = my_h1;                |     // all other elements set to Invalid
 *                                    |     u_h1 = my_h1;
 *                                    | } else {
 *                                    |     // all elements set to Invalid
 *                                    |     u_h1.setInvalid();
 *                                    |     // all other elements set to Invalid
 *                                    | }
 *   b) u.h1 = {16W1}                 | This is already transformed into individual element copy
 *                                    | by earlier passes and individual assignment is translated
 *                                    | as same as (a)
 *   c) u1.h1 = u2.h1                 | same as a) with my_h1 replaced with u2_h1
 *   d) u1 = u2                       | Whole-union copies are lowered from snapshots of the
 *                                    | source members when either side is flattened; copies of
 *                                    | unions that remain union-typed are preserved.
 *   e) a = u.isValid()               | tmp = 0;
 *   Only one element should be valid | for elements in union
 *                                    |     if (element.isvalid)
 *                                    |         tmp += 1;
 *                                    | a = tmp == 1
 *
 * 2) When isValid is used as if statement's condition or switch expression, the expression is
 *    replaced with tmp calculated in (1e)
 *   a) switch(u.isValid())           | switch (tmp == 1)
 *   b) if(u.isValid())               | if (tmp == 1)
 * 3) When setValid or setInvalid is called on an element of a flattened union, the call is followed
 *    by setInvalid for the rest of the elements.
 * 4) Extracting into an element of a flattened union is followed by setInvalid for the rest of the
 *    elements.
 * 5) Equality/inequality comparisons on unions are unrolled into element-wise comparisons by
 *    earlier passes and hence no-action required here.
 */
class HandleValidityHeaderUnion : public Transform {
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;
    bool flattenStacks;
    std::set<int> retainedUnionStackTemps;
    IR::IndexedVector<IR::Declaration> toInsert;  // temporaries

    bool isFlattened(const IR::Expression *u) const;

 public:
    HandleValidityHeaderUnion(P4::ReferenceMap *refMap, P4::TypeMap *typeMap, bool flattenStacks)
        : refMap(refMap), typeMap(typeMap), flattenStacks(flattenStacks) {
        setName("HandleValidityHeaderUnion");
    }
    const IR::Node *preorder(IR::P4Program *program) override;
    const IR::Node *postorder(IR::AssignmentStatement *assn) override;
    const IR::Node *postorder(IR::IfStatement *a) override;
    const IR::Node *postorder(IR::SwitchStatement *a) override;
    const IR::Node *postorder(IR::MethodCallStatement *mcs) override;
    const IR::Node *postorder(IR::P4Parser *parser) override;
    const IR::Node *postorder(IR::P4Control *control) override;
    const IR::Node *postorder(IR::P4Action *action) override;
    const IR::MethodCallStatement *processValidityForStr(const IR::Statement *s,
                                                         const IR::Member *m, cstring headerElement,
                                                         cstring setValid);
    const IR::Node *setInvalidforRest(const IR::Statement *s, const IR::Member *m,
                                      const IR::Type_HeaderUnion *hu, cstring exclude,
                                      bool setValidforCurrMem);
    const IR::Node *expandIsValid(const IR::Statement *a, const IR::MethodCallExpression *mce,
                                  IR::IndexedVector<IR::StatOrDecl> &code_block);
};

/** Lower push_front/pop_front on a header union stack into whole-union element copies and
 * invalidations. Runs before HandleValidityHeaderUnion (so the copies get validity handling) and
 * before DoFlattenHeaderUnionStack (which only rewrites [] index accesses).
 */
class DoExpandHeaderUnionStackPushPop : public Transform {
    P4::TypeMap *typeMap;

 public:
    explicit DoExpandHeaderUnionStackPushPop(P4::TypeMap *typeMap) : typeMap(typeMap) {
        setName("DoExpandHeaderUnionStackPushPop");
    }
    const IR::Node *postorder(IR::MethodCallStatement *mcs) override;
};

class RemoveUnusedHUDeclarations : public Transform {
    const UsedDeclSet &used;

 public:
    explicit RemoveUnusedHUDeclarations(const UsedDeclSet &used) : used(used) {}

    const IR::Node *preorder(IR::Type_HeaderUnion *type) override {
        if (!used.isUsed(getOriginal<IR::IDeclaration>())) return nullptr;
        return type;
    }
};

class CollectUsedDirectHeaderUnionTypeReferences : public Inspector {
    UsedDeclSet &used;

    void collect(const IR::Type *type) {
        if (auto headerUnion = type->to<IR::Type_HeaderUnion>()) {
            used.setUsed(headerUnion);
        } else if (auto array = type->to<IR::Type_Array>()) {
            collect(array->elementType);
        } else if (auto tuple = type->to<IR::Type_Tuple>()) {
            for (auto component : tuple->components) collect(component);
        } else if (auto structLike = type->to<IR::Type_StructLike>()) {
            for (auto field : structLike->fields) collect(field->type);
        }
    }

 public:
    explicit CollectUsedDirectHeaderUnionTypeReferences(UsedDeclSet &used) : used(used) {}

    void postorder(const IR::Declaration_Variable *variable) override { collect(variable->type); }

    void postorder(const IR::Parameter *parameter) override { collect(parameter->type); }

    void postorder(const IR::StructField *field) override { collect(field->type); }
};

class RemoveAllUnusedHUDDeclarations : public PassManager {
    UsedDeclSet used;

 public:
    RemoveAllUnusedHUDDeclarations()
        : PassManager({
              new CollectUsedDeclarations(used),
              new CollectUsedDirectHeaderUnionTypeReferences(used),
              new RemoveUnusedHUDeclarations(used),
          }) {
        setName("RemoveAllUnusedHUDDeclarations");
        setStopOnError(true);
    }
};

/** Passmanager to group necessary passes for flattening header unions
 * - RemoveAllUnusedDeclarations pass is used to remove the local standalone header union
 *   variable declarations
 * - The header union flattening pass introduces if statements within parser, RemoveParserIfs
 *   pass is used to convert these if statements to transition select statements
 */
class FlattenHeaderUnion : public PassManager {
 public:
    FlattenHeaderUnion(P4::ReferenceMap *refMap, P4::TypeMap *typeMap, bool loopsUnroll = true) {
        passes.push_back(new P4::TypeChecking(refMap, typeMap));
        if (loopsUnroll) {
            passes.push_back(new DoExpandHeaderUnionStackPushPop(typeMap));
            passes.push_back(new P4::ClearTypeMap(typeMap));
            passes.push_back(new P4::TypeInference(typeMap, false));
            passes.push_back(new P4::TypeChecking(refMap, typeMap));
        }
        passes.push_back(new HandleValidityHeaderUnion(refMap, typeMap, loopsUnroll));
        // Stack flattening is only applicable if parser loops are unrolled and
        // header union stack elements are accessed using [] notation. This pass does not handle
        // .next .last etc accessors for stack elements.
        if (loopsUnroll) {
            // HandleValidityHeaderUnion may add temporaries for assignments between members of
            // the same union. Refresh the type map before DoFlattenHeaderUnionStack inspects local
            // declarations.
            passes.push_back(new P4::ClearTypeMap(typeMap));
            passes.push_back(new P4::TypeInference(typeMap, false));
            passes.push_back(new P4::TypeChecking(refMap, typeMap));
            passes.push_back(new DoFlattenHeaderUnionStack(refMap, typeMap));
            passes.push_back(new P4::RemoveAllUnusedDeclarations(RemoveUnusedPolicy()));
        }
        passes.push_back(new P4::ClearTypeMap(typeMap));
        passes.push_back(new P4::TypeInference(typeMap, false));
        passes.push_back(new P4::TypeChecking(refMap, typeMap));
        passes.push_back(new DoFlattenHeaderUnion(refMap, typeMap, loopsUnroll));
        passes.push_back(new P4::RemoveAllUnusedDeclarations(RemoveUnusedPolicy()));
        passes.push_back(new P4::RemoveAllUnusedHUDDeclarations());
        passes.push_back(new P4::ClearTypeMap(typeMap));
        passes.push_back(new P4::TypeChecking(nullptr, typeMap));
        passes.push_back(new P4::RemoveParserIfs(typeMap));
    }
};
}  // namespace P4

#endif /* MIDEND_FLATTENUNIONS_H_ */
