/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_EBPF_CODEGEN_H_
#define BACKENDS_EBPF_CODEGEN_H_

#include "frontends/p4/typeMap.h"
#include "ir/ir.h"
#include "lib/sourceCodeBuilder.h"
#include "target.h"

namespace P4 {

class ReferenceMap;

}

namespace P4::EBPF {

class CodeBuilder : public Util::SourceCodeBuilder {
 public:
    const Target *target;
    explicit CodeBuilder(const Target *target) : target(target) {}
};

/// Visitor for generating C for EBPF.
/// This visitor is invoked on various subtrees.
class CodeGenInspector : public Inspector {
 protected:
    CodeBuilder *builder;
    P4::ReferenceMap *refMap;
    P4::TypeMap *typeMap;
    std::map<const IR::Parameter *, const IR::Parameter *> substitution;
    /// asPointerVariables stores the list of string expressions that
    /// should be emitted as pointer variables.
    std::set<cstring> asPointerVariables;

    /// Since CodeGenInspector also generates C comments,
    /// this variable keeps track of the current comment depth.
    int commentDescriptionDepth = 0;

 public:
    int expressionPrecedence;  /// precedence of current IR::Operation
    CodeGenInspector(P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : builder(nullptr),
          refMap(refMap),
          typeMap(typeMap),
          expressionPrecedence(DBPrint::Prec_Low) {
        CHECK_NULL(refMap);
        CHECK_NULL(typeMap);
        visitDagOnce = false;
    }

    void setBuilder(CodeBuilder *builder) {
        CHECK_NULL(builder);
        this->builder = builder;
    }

    void substitute(const IR::Parameter *p, const IR::Parameter *with);
    /// Bind @p param to a C local with a fresh name derived from @p base, and use that name for
    /// all references to @p param. Returns the parameter that names the local.
    const IR::Parameter *bindToLocal(const IR::Parameter *param, cstring base);
    void copySubstitutions(CodeGenInspector *other) {
        for (auto s : other->substitution) substitute(s.first, s.second);
    }

    void useAsPointerVariable(cstring name) { this->asPointerVariables.insert(name); }
    void copyPointerVariables(CodeGenInspector *other) {
        for (auto s : other->asPointerVariables) {
            this->asPointerVariables.insert(s);
        }
    }
    bool isPointerVariable(cstring name) { return asPointerVariables.count(name) > 0; }

    bool notSupported(const IR::Node *n) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED, "%1%: not yet implemented", n);
        return false;
    }

    bool preorder(const IR::Expression *expression) override { return notSupported(expression); }
    bool preorder(const IR::Range *expression) override { return notSupported(expression); }
    bool preorder(const IR::Mask *expression) override { return notSupported(expression); }
    bool preorder(const IR::Slice *expression) override  // should not happen
    {
        return notSupported(expression);
    }
    bool preorder(const IR::StringLiteral *expression) override;
    bool preorder(const IR::ListExpression *expression) override;
    bool preorder(const IR::PathExpression *expression) override;
    bool preorder(const IR::Constant *expression) override;
    bool preorder(const IR::Declaration_Variable *decl) override;
    bool preorder(const IR::BoolLiteral *b) override;
    bool preorder(const IR::Cast *c) override;
    bool preorder(const IR::Operation_Binary *b) override;
    bool preorder(const IR::Operation_Unary *u) override;
    bool preorder(const IR::ArrayIndex *a) override;
    bool preorder(const IR::Mux *a) override;
    bool preorder(const IR::Member *e) override;
    bool preorder(const IR::MethodCallExpression *expression) override;
    bool comparison(const IR::Operation_Relation *comp);
    bool preorder(const IR::Equ *e) override { return comparison(e); }
    bool preorder(const IR::Neq *e) override { return comparison(e); }
    bool preorder(const IR::Path *path) override;
    bool preorder(const IR::StructExpression *expr) override;

    bool preorder(const IR::Type_Typedef *type) override;
    bool preorder(const IR::Type_Enum *type) override;
    void emitAssignStatement(const IR::Type *ltype, const IR::Expression *lexpr, cstring lpath,
                             const IR::Expression *rexpr);
    bool preorder(const IR::BaseAssignmentStatement *s) override { return notSupported(s); }
    bool preorder(const IR::AssignmentStatement *s) override;
    bool preorder(const IR::BlockStatement *s) override;
    bool preorder(const IR::MethodCallStatement *s) override;
    bool preorder(const IR::EmptyStatement *s) override;
    bool preorder(const IR::ReturnStatement *s) override;
    bool preorder(const IR::ExitStatement *s) override;
    bool preorder(const IR::IfStatement *s) override;

    void widthCheck(const IR::Node *node) const;
    bool scalarType(const IR::Node *node) const;

    /// Emit a cast from a value of more than 64 bits, which is stored as an array of bytes. Only
    /// casts to bit<N> with N <= 64, of a field or a variable whose width is a multiple of 8, are
    /// supported.
    void emitCastFromByteArray(const IR::Cast *c, const IR::Type_Bits *srcType);

    /// Emit a complete binary operation when a target has a specialized
    /// lowering. Return true when the operation was emitted and the generic
    /// wrapper must not add anything around it.
    virtual bool emitBinaryOperationAsWhole(const IR::Operation_Binary * /*b*/) { return false; }
    /// Emit the operands and operator of a binary expression.
    virtual void emitBinaryOperationOperands(const IR::Operation_Binary *b);
    /// Emit the operands of a scalar comparison.
    virtual void emitScalarComparisonOperands(const IR::Operation_Relation *b);
    /// Emit the operands of an aggregate comparison between __builtin_memcmp's
    /// parentheses.
    virtual void emitMemcmpComparisonOperands(const IR::Operation_Relation *b);
};

class EBPFInitializerUtils {
 public:
    /// return *real* number of bits required by type
    static unsigned ebpfTypeWidth(P4::TypeMap *typeMap, const IR::Expression *expr);

    /// Generate hex string and prepend it with zeroes when shorter than required width.
    static cstring genHexStr(const big_int &value, unsigned width, const IR::Expression *expr);
};

}  // namespace P4::EBPF

#endif /* BACKENDS_EBPF_CODEGEN_H_ */
