// Copyright 2022 Intel Corporation
// SPDX-FileCopyrightText: 2022 Intel Corporation
//
// SPDX-License-Identifier: Apache-2.0

#include "redundantParsers.h"

#include "frontends/common/resolveReferences/referenceMap.h"
#include "frontends/p4/methodInstance.h"

namespace P4 {
bool FindRedundantParsers::preorder(const IR::P4Parser *parser) {
    for (const IR::ParserState *state : parser->states) {
        if (state->name != IR::ParserState::start) {
            continue;
        }
        const auto *pathExpr = state->selectExpression->to<IR::PathExpression>();
        if (!pathExpr || pathExpr->path->name != IR::ParserState::accept ||
            !state->components.empty()) {
            continue;
        }
        LOG4("Found redundant parser " << parser->name);
        redundantParsers.insert(parser);
    }
    return false;
}

const IR::Node *EliminateSubparserCalls::postorder(IR::MethodCallStatement *mcs) {
    // Only remove redundant parser applications in parser states. Parser applications
    // made in illegal locations (such as control blocks) will be detected by and error
    // will be reported in later passes (i.e. DiscoverInlining).
    if (!isInContext<IR::ParserState>()) return mcs;

    auto mi = MethodInstance::resolve(mcs->methodCall, this, typeMap, true);
    if (!mi->isApply()) return mcs;

    auto apply = mi->to<ApplyMethod>()->applyObject;
    auto parser = apply->to<IR::Type_Parser>();
    if (!parser) return mcs;

    auto declInstance = mi->object->to<IR::Declaration_Instance>();
    if (!declInstance) return mcs;

    const IR::Type *type = declInstance->type;
    if (const auto *ts = type->to<IR::Type_Specialized>()) type = ts->baseType;
    const auto *tn = type->to<IR::Type_Name>();
    if (!tn) return mcs;
    auto decl = getDeclaration(tn->path);
    auto p4parser = decl ? decl->to<IR::P4Parser>() : nullptr;
    if (!p4parser || !redundantParsers.count(p4parser)) return mcs;

    LOG4("Removing apply call to redundant parser " << parser->getName() << ": " << *mcs);
    return nullptr;
}
}  // namespace P4
