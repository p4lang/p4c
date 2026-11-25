// Copyright 2017 VMware, Inc.
// SPDX-FileCopyrightText: 2017 VMware, Inc.
//
// SPDX-License-Identifier: Apache-2.0

#include "expandEmit.h"

#include "frontends/p4/coreLibrary.h"
#include "frontends/p4/methodInstance.h"

namespace P4 {

bool DoExpandEmit::expandArg(const IR::Type *type, const IR::Argument *arg,
                             std::vector<const IR::Argument *> *result,
                             std::vector<const IR::Type *> *resultTypes) {
    if (type->is<IR::Type_Header>()) {
        result->push_back(arg);
        resultTypes->push_back(type);
        return false;
    } else if (auto st = type->to<IR::Type_Array>()) {
        int size = st->getSize();
        for (int i = 0; i < size; i++) {
            auto index = new IR::Constant(i);
            auto element = new IR::Argument(arg->srcInfo, arg->name,
                                            new IR::ArrayIndex(arg->expression, index));
            expandArg(st->elementType, element, result, resultTypes);
        }
        return true;
    } else if (auto tup = type->to<IR::Type_BaseList>()) {
        auto le = arg->expression->to<IR::ListExpression>();
        BUG_CHECK(!le || le->size() == tup->getSize(), "%1%: tuple size mismatch", arg);
        for (size_t i = 0; i < tup->getSize(); i++) {
            auto element = le ? le->components.at(i)
                              : new IR::ArrayIndex(arg->expression, new IR::Constant(i));
            auto expr = new IR::Argument(arg->srcInfo, arg->name, element);
            auto type = tup->components.at(i);
            expandArg(type, expr, result, resultTypes);
        }
        return true;
    } else {
        BUG_CHECK(type->is<IR::Type_StructLike>(), "%1%: expected a struct or header_union type",
                  type);
        auto strct = type->to<IR::Type_StructLike>();
        for (auto f : strct->fields) {
            auto expr =
                new IR::Argument(arg->srcInfo, arg->name, new IR::Member(arg->expression, f->name));
            auto type = typeMap->getTypeType(f->type, true);
            expandArg(type, expr, result, resultTypes);
        }
        return true;
    }
}

const IR::Node *DoExpandEmit::postorder(IR::MethodCallStatement *statement) {
    auto mi = MethodInstance::resolve(statement->methodCall, this, typeMap);
    if (auto em = mi->to<P4::ExternMethod>()) {
        if (em->originalExternType->name.name == P4::P4CoreLibrary::instance().packetOut.name &&
            em->method->name.name == P4::P4CoreLibrary::instance().packetOut.emit.name) {
            if (em->expr->arguments->size() != 1) {
                ::P4::error(ErrorType::ERR_UNEXPECTED, "%1%: expected exactly 1 argument",
                            statement);
                return statement;
            }

            auto arg0 = em->expr->arguments->at(0);
            auto type = typeMap->getType(arg0, true);
            std::vector<const IR::Argument *> expansion;
            std::vector<const IR::Type *> expansionTypes;
            if (expandArg(type, arg0, &expansion, &expansionTypes)) {
                IR::IndexedVector<IR::StatOrDecl> vec;
                auto it = expansionTypes.begin();
                for (auto e : expansion) {
                    auto method = statement->methodCall->method->clone();
                    auto argType = *it;
                    auto args = new IR::Vector<IR::Argument>();
                    args->push_back(e);
                    auto typeArgs = new IR::Vector<IR::Type>();
                    typeArgs->push_back(argType->getP4Type());
                    auto mce = new IR::MethodCallExpression(statement->methodCall->srcInfo, method,
                                                            typeArgs, args);
                    auto stat = new IR::MethodCallStatement(mce);
                    vec.push_back(stat);
                    ++it;
                }
                return new IR::BlockStatement(std::move(vec));
            }
        }
    }
    return statement;
}

}  // namespace P4
