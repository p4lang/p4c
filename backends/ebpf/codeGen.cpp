// SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
// Copyright 2013-present Barefoot Networks, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "codeGen.h"

#include "ebpfModel.h"
#include "ebpfObject.h"
#include "ebpfType.h"
#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/p4/enumInstance.h"
#include "frontends/p4/methodInstance.h"

namespace P4::EBPF {

void CodeGenInspector::substitute(const IR::Parameter *p, const IR::Parameter *with) {
    substitution.emplace(p, with);
}

const IR::Parameter *CodeGenInspector::bindToLocal(const IR::Parameter *param, cstring base) {
    auto *local = param->clone();
    local->name = refMap->newName(EBPFModel::reserved(base));
    substitute(param, local);
    return local;
}

bool CodeGenInspector::preorder(const IR::Constant *expression) {
    unsigned width = EBPFInitializerUtils::ebpfTypeWidth(typeMap, expression);

    if (EBPFScalarType::generatesScalar(width)) {
        builder->append(Util::toString(expression->value, 0, false, expression->base));
        return true;
    }

    cstring str = EBPFInitializerUtils::genHexStr(expression->value, width, expression);
    bool networkOrder = builder->target->wideValuesInNetworkOrder();
    size_t bytes = str.size() / 2;
    builder->append("{ ");
    for (size_t i = 0; i < bytes; ++i)
        builder->appendFormat("0x%v, ", str.substr(2 * (networkOrder ? i : bytes - 1 - i), 2));
    builder->append("}");

    return false;
}

bool CodeGenInspector::preorder(const IR::StringLiteral *expression) {
    builder->appendFormat("\"%v\"", expression->toString());
    return true;
}

bool CodeGenInspector::preorder(const IR::Declaration_Variable *decl) {
    auto type = EBPFTypeFactory::instance->create(decl->type);
    type->declare(builder, decl->name.name, false);
    if (decl->initializer != nullptr) {
        builder->append(" = ");
        visit(decl->initializer);
    }
    builder->endOfStatement();
    return false;
}

// We count on the optimizer to get rid of 64-bit arithmetic when it's unnecessary
static cstring getMask(P4::TypeMap *typeMap, const IR::Node *node) {
    auto type = typeMap->getType(node, true);
    cstring mask = cstring::empty;
    if (auto tb = type->to<IR::Type_Bits>()) {
        if (tb->size != 8 && tb->size != 16 && tb->size != 32 && tb->size != 64)
            mask = " & ((1ULL << " + Util::toString(tb->size) + ") - 1)";
    }
    return mask;
}

void CodeGenInspector::emitBinaryOperationOperands(const IR::Operation_Binary *b) {
    visit(b->left);
    builder->spc();
    builder->append(b->getStringOp());
    builder->spc();
    int prec = expressionPrecedence;
    expressionPrecedence = b->getPrecedence() + 1;
    visit(b->right);
    expressionPrecedence = prec;
}

void CodeGenInspector::emitScalarComparisonOperands(const IR::Operation_Relation *b) {
    visit(b->left);
    builder->spc();
    builder->append(b->getStringOp());
    builder->spc();
    visit(b->right);
}

void CodeGenInspector::emitMemcmpComparisonOperands(const IR::Operation_Relation *b) {
    visit(b->left);
    builder->append(", &");
    visit(b->right);
}

bool CodeGenInspector::preorder(const IR::Operation_Binary *b) {
    if (emitBinaryOperationAsWhole(b)) return false;
    if (!b->is<IR::BOr>() && !b->is<IR::BAnd>() && !b->is<IR::BXor>() && !b->is<IR::Equ>() &&
        !b->is<IR::Neq>())
        widthCheck(b);
    cstring mask = getMask(typeMap, b);
    int prec = expressionPrecedence;
    bool useParens = getParent<IR::IfStatement>() == nullptr || mask != "";
    if (mask != "") builder->append("(");
    if (useParens) builder->append("(");
    emitBinaryOperationOperands(b);
    if (useParens) builder->append(")");
    builder->append(mask);
    expressionPrecedence = prec;
    if (mask != "") builder->append(")");
    return false;
}

bool CodeGenInspector::comparison(const IR::Operation_Relation *b) {
    auto type = typeMap->getType(b->left);
    auto et = EBPFTypeFactory::instance->create(type);

    bool scalar = (et->is<EBPFScalarType>() &&
                   EBPFScalarType::generatesScalar(et->to<EBPFScalarType>()->widthInBits())) ||
                  et->is<EBPFBoolType>();
    if (scalar) {
        int prec = expressionPrecedence;
        bool useParens = prec > b->getPrecedence();
        if (useParens) builder->append("(");
        emitScalarComparisonOperands(b);
        if (useParens) builder->append(")");
    } else {
        if (!et->is<IHasWidth>())
            BUG("%1%: Comparisons for type %2% not yet implemented", b->left, type);
        unsigned width = et->to<IHasWidth>()->implementationWidthInBits();
        builder->append("__builtin_memcmp(&");
        emitMemcmpComparisonOperands(b);
        builder->appendFormat(", %d)", width / 8);
    }
    return false;
}

bool CodeGenInspector::preorder(const IR::Mux *b) {
    int prec = expressionPrecedence;
    bool useParens = prec >= b->getPrecedence();
    if (useParens) builder->append("(");
    expressionPrecedence = b->getPrecedence();
    visit(b->e0);
    builder->append(" ? ");
    expressionPrecedence = DBPrint::Prec_Low;
    visit(b->e1);
    builder->append(" : ");
    expressionPrecedence = b->getPrecedence();
    visit(b->e2);
    expressionPrecedence = prec;
    if (useParens) builder->append(")");
    return false;
}

bool CodeGenInspector::preorder(const IR::Operation_Unary *u) {
    widthCheck(u);
    int prec = expressionPrecedence;
    cstring mask = getMask(typeMap, u);
    bool useParens = prec > u->getPrecedence() || mask != "";
    if (mask != "") builder->append("(");
    if (useParens) builder->append("(");
    builder->append(u->getStringOp());
    expressionPrecedence = u->getPrecedence();
    visit(u->expr);
    expressionPrecedence = prec;
    if (useParens) builder->append(")");
    builder->append(mask);
    if (mask != "") builder->append(")");
    return false;
}

bool CodeGenInspector::preorder(const IR::ArrayIndex *a) {
    int prec = expressionPrecedence;
    bool useParens = prec > a->getPrecedence();
    if (useParens) builder->append("(");
    expressionPrecedence = a->getPrecedence();
    visit(a->left);
    builder->append("[");
    expressionPrecedence = DBPrint::Prec_Low;
    visit(a->right);
    builder->append("]");
    if (useParens) builder->append(")");
    expressionPrecedence = prec;
    return false;
}

void CodeGenInspector::emitCastFromByteArray(const IR::Cast *c, const IR::Type_Bits *srcType) {
    unsigned srcWidth = srcType->width_bits();
    if (!c->expr->is<IR::Member>() && !c->expr->is<IR::PathExpression>()) {
        // A computation on the wide value, such as the shift of a slice that does not start at
        // bit 0.
        widthCheck(c->expr);
        return;
    }
    const auto *dstType = typeMap->getType(c, true)->to<IR::Type_Bits>();
    if (dstType == nullptr || !EBPFScalarType::generatesScalar(dstType->width_bits())) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: Casts from %2% are only supported to at most 64 bits", c, srcType);
        return;
    }
    unsigned dstWidth = dstType->width_bits();
    if (dstWidth == 0) {
        // The only value of bit<0>.
        builder->append("0");
        return;
    }
    if (srcWidth % 8 != 0 || dstType->isSigned) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: Casts from %2% to %3% are not supported", c, srcType, dstType);
        return;
    }

    // A C cast of the array would convert its address. Build the value from the bytes that hold
    // its low-order bits. The outer cast undoes the promotion of narrow types to int.
    unsigned srcBytes = srcWidth / 8;
    unsigned bytes = ROUNDUP(dstWidth, 8);
    bool networkOrder = builder->target->wideValuesInNetworkOrder();
    auto *resultType = EBPFTypeFactory::instance->create(dstType);
    cstring mask = getMask(typeMap, c);
    int prec = expressionPrecedence;

    builder->append("((");
    resultType->emit(builder);
    builder->append(")((");
    for (unsigned i = 0; i < bytes; i++) {
        // The byte that holds bits 8 * k to 8 * k + 7 of the value.
        unsigned k = bytes - 1 - i;
        if (i != 0) builder->append(" | ");
        builder->append("((");
        resultType->emit(builder);
        builder->append(")");
        expressionPrecedence = DBPrint::Prec_Postfix;
        visit(c->expr);
        builder->appendFormat("[%u]", networkOrder ? srcBytes - 1 - k : k);
        if (k != 0) builder->appendFormat(" << %u", 8 * k);
        builder->append(")");
    }
    builder->append(")");
    builder->append(mask);
    builder->append("))");
    expressionPrecedence = prec;
}

bool CodeGenInspector::preorder(const IR::Cast *c) {
    auto srcType = typeMap->getType(c->expr, true)->to<IR::Type_Bits>();
    if (srcType != nullptr && !EBPFScalarType::generatesScalar(srcType->width_bits())) {
        emitCastFromByteArray(c, srcType);
        return false;
    }
    int prec = expressionPrecedence;
    bool useParens = prec > c->getPrecedence();
    if (useParens) builder->append("(");
    builder->append("(");
    auto et = EBPFTypeFactory::instance->create(c->destType);
    et->emit(builder);
    builder->append(")");
    expressionPrecedence = c->getPrecedence();
    visit(c->expr);
    expressionPrecedence = prec;
    if (useParens) builder->append(")");
    return (false);
}

bool CodeGenInspector::preorder(const IR::Member *expression) {
    bool isErrorAccess = false;
    if (auto tne = expression->expr->to<IR::TypeNameExpression>()) {
        if (auto tn = tne->typeName->to<IR::Type_Name>()) {
            if (tn->path->name.name == IR::Type_Error::error) isErrorAccess = true;
        }
    }

    int prec = expressionPrecedence;
    expressionPrecedence = expression->getPrecedence();
    auto ei = P4::EnumInstance::resolve(expression, typeMap);
    if (ei == nullptr && !isErrorAccess) {
        visit(expression->expr);
        auto pe = expression->expr->to<IR::PathExpression>();
        if (pe != nullptr && isPointerVariable(pe->path->name.name)) {
            builder->append("->");
        } else {
            builder->append(".");
        }
    }
    builder->append(expression->member);
    expressionPrecedence = prec;
    return false;
}

bool CodeGenInspector::preorder(const IR::PathExpression *expression) {
    if (auto *decl = refMap->getDeclaration(expression->path)) {
        if (auto *local = ::P4::get(substitution, decl->to<IR::Parameter>())) {
            builder->append(local->name);
            return false;
        }
    }
    visit(expression->path);
    return false;
}

bool CodeGenInspector::preorder(const IR::Path *p) {
    if (p->absolute) ::P4::error(ErrorType::ERR_EXPECTED, "%1%: Unexpected absolute path", p);
    builder->append(p->name);
    return false;
}

bool CodeGenInspector::preorder(const IR::StructExpression *expr) {
    builder->append("(struct ");
    CHECK_NULL(expr->structType);
    visit(expr->structType);
    builder->append(")");
    builder->append("{");
    bool first = true;
    for (auto c : expr->components) {
        if (!first) builder->append(", ");
        builder->append(".");
        builder->append(c->name);
        builder->append(" = ");
        visit(c->expression);
        first = false;
    }
    builder->append("}");

    return false;
}

bool CodeGenInspector::preorder(const IR::BoolLiteral *b) {
    builder->append(b->toString());
    return false;
}

bool CodeGenInspector::preorder(const IR::ListExpression *expression) {
    bool first = true;
    int prec = expressionPrecedence;
    expressionPrecedence = DBPrint::Prec_Low;
    for (auto e : expression->components) {
        if (!first) builder->append(", ");
        first = false;
        visit(e);
    }
    expressionPrecedence = prec;
    return false;
}

bool CodeGenInspector::preorder(const IR::MethodCallExpression *expression) {
    auto mi = P4::MethodInstance::resolve(expression, refMap, typeMap);
    auto bim = mi->to<P4::BuiltInMethod>();
    if (bim != nullptr) {
        builder->emitIndent();
        if (bim->name == IR::Type_Header::isValid) {
            visit(bim->appliedTo);
            builder->append(".ebpf_valid");
            return false;
        } else if (bim->name == IR::Type_Header::setValid) {
            visit(bim->appliedTo);
            builder->append(".ebpf_valid = true");
            return false;
        } else if (bim->name == IR::Type_Header::setInvalid) {
            visit(bim->appliedTo);
            builder->append(".ebpf_valid = false");
            return false;
        }
    }

    int prec = expressionPrecedence;
    expressionPrecedence = DBPrint::Prec_Postfix;
    visit(expression->method);
    builder->append("(");
    bool first = true;
    for (auto p : mi->substitution.getParametersInArgumentOrder()) {
        if (!first) builder->append(", ");
        expressionPrecedence = DBPrint::Prec_Low;
        first = false;

        if (p->direction == IR::Direction::Out || p->direction == IR::Direction::InOut)
            builder->append("&");
        auto arg = mi->substitution.lookup(p);
        visit(arg);
    }
    builder->append(")");
    expressionPrecedence = prec;
    return false;
}

/////////////////////////////////////////

bool CodeGenInspector::preorder(const IR::Type_Typedef *type) {
    auto et = EBPFTypeFactory::instance->create(type->type);
    builder->append("typedef ");
    et->emit(builder);
    builder->spc();
    builder->append(type->name);
    builder->endOfStatement();
    return false;
}

bool CodeGenInspector::preorder(const IR::Type_Enum *type) {
    builder->append("enum ");
    builder->append(type->name);
    builder->spc();
    builder->blockStart();
    for (auto e : type->getDeclarations()) {
        builder->emitIndent();
        builder->append(e->getName().name);
        builder->appendLine(",");
    }
    builder->blockEnd(true);
    return false;
}

void CodeGenInspector::emitAssignStatement(const IR::Type *ltype, const IR::Expression *lexpr,
                                           cstring lpath, const IR::Expression *rexpr) {
    builder->emitIndent();
    auto ebpfType = EBPFTypeFactory::instance->create(ltype);
    bool memcpy = false;
    EBPFScalarType *scalar = nullptr;
    unsigned width = 0;

    if (ebpfType->is<EBPFScalarType>()) {
        scalar = ebpfType->to<EBPFScalarType>();
        width = scalar->implementationWidthInBits();
        memcpy = !EBPFScalarType::generatesScalar(width);
    }
    builder->emitIndent();
    if (memcpy) {
        builder->append("__builtin_memcpy(&");
        if (lexpr != nullptr) {
            visit(lexpr);
        } else {
            builder->append(lpath);
        }
        builder->append(", &");
        if (rexpr->is<IR::Constant>()) {
            builder->appendFormat("(u8[%u])", scalar->bytesRequired());
        }
        visit(rexpr);
        builder->appendFormat(", %d)", scalar->bytesRequired());
    } else {
        if (lexpr != nullptr) {
            visit(lexpr);
        } else {
            builder->append(lpath);
        }
        builder->append(" = ");
        visit(rexpr);
    }
    builder->endOfStatement();
}

bool CodeGenInspector::preorder(const IR::AssignmentStatement *a) {
    auto ltype = typeMap->getType(a->left);
    emitAssignStatement(ltype, a->left, nullptr, a->right);
    return false;
}

bool CodeGenInspector::preorder(const IR::BlockStatement *s) {
    builder->blockStart();
    bool first = true;
    for (auto a : s->components) {
        if (!first) {
            builder->newline();
            builder->emitIndent();
        }
        first = false;
        visit(a);
    }
    if (!s->components.empty()) builder->newline();
    builder->blockEnd(false);
    return false;
}

/// This is correct only after inlining.
bool CodeGenInspector::preorder(const IR::ExitStatement *) {
    builder->append("return");
    builder->endOfStatement();
    return false;
}

bool CodeGenInspector::preorder(const IR::ReturnStatement *) {
    builder->append("return");
    builder->endOfStatement();
    return false;
}

bool CodeGenInspector::preorder(const IR::EmptyStatement *) {
    builder->endOfStatement();
    return false;
}

bool CodeGenInspector::preorder(const IR::IfStatement *s) {
    builder->append("if (");
    visit(s->condition);
    builder->append(") ");
    if (!s->ifTrue->is<IR::BlockStatement>()) {
        builder->increaseIndent();
        builder->newline();
        builder->emitIndent();
    }
    visit(s->ifTrue);
    if (!s->ifTrue->is<IR::BlockStatement>()) builder->decreaseIndent();
    if (s->ifFalse != nullptr) {
        builder->newline();
        builder->emitIndent();
        builder->append("else ");
        if (!s->ifFalse->is<IR::BlockStatement>()) {
            builder->increaseIndent();
            builder->newline();
            builder->emitIndent();
        }
        visit(s->ifFalse);
        if (!s->ifFalse->is<IR::BlockStatement>()) builder->decreaseIndent();
    }
    return false;
}

bool CodeGenInspector::preorder(const IR::MethodCallStatement *s) {
    visit(s->methodCall);
    builder->endOfStatement();
    return false;
}

void CodeGenInspector::widthCheck(const IR::Node *node) const {
    // This is a temporary solution.
    // Rather than generate incorrect results, we reject programs that
    // do not perform arithmetic on machine-supported widths.
    // In the future we will support a wider range of widths
    CHECK_NULL(node);
    auto type = typeMap->getType(node, true);
    auto tb = type->to<IR::Type_Bits>();
    if (tb == nullptr) return;
    if (tb->size % 8 == 0 && EBPFScalarType::generatesScalar(tb->size)) return;

    if (tb->size <= 64) {
        if (!tb->isSigned) return;
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: Computations on signed %2% bits not yet supported", node, tb->size);
    }
    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "%1%: Computations on %2% bits not supported",
                node, tb->size);
}

bool CodeGenInspector::scalarType(const IR::Node *node) const {
    CHECK_NULL(node);
    auto type = typeMap->getType(node, true);
    auto tb = type->to<IR::Type_Bits>();
    return (!tb || (!(tb->size & 7) && EBPFScalarType::generatesScalar(tb->size)) ||
            ((tb->size <= 64) && !tb->isSigned));
}

unsigned EBPFInitializerUtils::ebpfTypeWidth(P4::TypeMap *typeMap, const IR::Expression *expr) {
    auto type = typeMap->getType(expr);
    if (type == nullptr) type = expr->type;
    if (type->is<IR::Type_InfInt>()) return 32;  // let's assume 32 bit for int type
    if (type->is<IR::Type_Set>()) type = type->to<IR::Type_Set>()->elementType;
    // FIXME: When a select expression from the parser supports more than one field then condition
    //        below takes into account only the first component, remaining fields will be ignored.
    if (type->is<IR::Type_List>()) type = type->to<IR::Type_List>()->components.front();

    auto ebpfType = EBPFTypeFactory::instance->create(type);
    if (auto scalar = ebpfType->to<EBPFScalarType>()) {
        unsigned width = scalar->implementationWidthInBits();
        unsigned alignment = scalar->alignment() * 8;
        unsigned units = ROUNDUP(width, alignment);
        return units * alignment;
    }
    return 8;  // assume 1 byte if not available such information
}

cstring EBPFInitializerUtils::genHexStr(const big_int &value, unsigned width,
                                        const IR::Expression *expr) {
    // the required length of hex string, must be an even number
    unsigned nibbles = 2 * ROUNDUP(width, 8);
    auto str = value.str(0, std::ios_base::hex);
    if (str.size() < nibbles) str = std::string(nibbles - str.size(), '0') + str;
    BUG_CHECK(str.size() == nibbles, "%1%: value size does not match %2% bits", expr, width);
    return str;
}

}  // namespace P4::EBPF
