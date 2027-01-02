/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ebpfFilterCodeGen.h"

#include "backends/ebpf/ebpfType.h"

namespace P4::EBPF {

bool FilterCodeGenInspector::preorder(const IR::ForStatement *s) {
    // Hoist initializers out of the C for-init clause.
    builder->blockStart();
    builder->emitIndent();
    bool first = true;
    for (auto *init : s->init) {
        if (!first) {
            builder->newline();
            builder->emitIndent();
        }
        first = false;
        visit(init);
    }
    if (!first) {
        builder->newline();
        builder->emitIndent();
    }
    builder->append("for (; ");
    if (s->condition != nullptr) visit(s->condition);
    builder->append("; ) ");
    builder->blockStart();
    builder->emitIndent();
    LoopLabels labels{refMap->newName("loop_update"), refMap->newName("loop_exit")};
    loopLabels.push_back(labels);
    visit(s->body);
    loopLabels.pop_back();
    // 'continue' target; updates follow.
    builder->newline();
    builder->emitIndent();
    builder->append(labels.update);
    builder->append(": ;");
    for (auto *update : s->updates) {
        builder->newline();
        builder->emitIndent();
        visit(update);
    }
    builder->newline();
    builder->blockEnd(false);
    builder->newline();
    builder->emitIndent();
    builder->append(labels.exit);
    builder->append(": ;");
    builder->newline();
    builder->blockEnd(false);
    return false;
}

bool FilterCodeGenInspector::preorder(const IR::ForInStatement *s) {
    auto *range = s->collection->to<IR::Range>();
    if (range == nullptr) return notSupported(s);
    auto *type = typeMap->getType(s->ref);
    if (type == nullptr && s->decl != nullptr) type = typeMap->getType(s->decl);
    if (type == nullptr) return notSupported(s);
    auto *bits = type->to<IR::Type_Bits>();
    if (bits == nullptr || bits->isSigned || !EBPFScalarType::generatesScalar(bits->size))
        return notSupported(s);
    // The range variable is assigned from a private iterator at each iteration.
    cstring endName = refMap->newName("for_in_end");
    cstring itName = refMap->newName("for_in_it");
    builder->blockStart();
    builder->emitIndent();
    EBPFTypeFactory::instance->create(type)->declare(builder, endName, false);
    builder->append(" = ");
    visit(range->right);
    builder->endOfStatement();
    builder->newline();
    builder->emitIndent();
    EBPFTypeFactory::instance->create(type)->declare(builder, itName, false);
    builder->append(" = ");
    visit(range->left);
    builder->endOfStatement();
    builder->newline();
    builder->emitIndent();
    builder->append("if (");
    builder->append(itName);
    builder->append(" <= ");
    builder->append(endName);
    builder->append(") ");
    builder->blockStart();
    builder->emitIndent();
    builder->append("for (;;) ");
    builder->blockStart();
    LoopLabels labels{refMap->newName("loop_update"), refMap->newName("loop_exit")};
    loopLabels.push_back(labels);
    builder->emitIndent();
    visit(s->ref);
    builder->append(" = ");
    builder->append(itName);
    builder->endOfStatement();
    visit(s->body);
    loopLabels.pop_back();
    // 'continue' target; advance the private iterator.
    builder->newline();
    builder->emitIndent();
    builder->append(labels.update);
    builder->append(": ;");
    builder->newline();
    builder->emitIndent();
    builder->append("if (");
    builder->append(itName);
    builder->append(" == ");
    builder->append(endName);
    builder->append(") goto ");
    builder->append(labels.exit);
    builder->append(";");
    builder->newline();
    builder->emitIndent();
    builder->append(itName);
    builder->append(" = ");
    builder->append(itName);
    builder->append(" + 1;");
    builder->newline();
    builder->blockEnd(false);
    builder->newline();
    builder->blockEnd(false);
    builder->newline();
    builder->emitIndent();
    builder->append(labels.exit);
    builder->append(": ;");
    builder->newline();
    builder->blockEnd(false);
    return false;
}

bool FilterCodeGenInspector::preorder(const IR::BreakStatement *) {
    if (loopLabels.empty()) {
        builder->append("break");
    } else {
        builder->append("goto ");
        builder->append(loopLabels.back().exit);
    }
    builder->endOfStatement();
    return false;
}

bool FilterCodeGenInspector::preorder(const IR::ContinueStatement *s) {
    if (loopLabels.empty()) return notSupported(s);
    builder->append("goto ");
    builder->append(loopLabels.back().update);
    builder->endOfStatement();
    return false;
}

}  // namespace P4::EBPF
