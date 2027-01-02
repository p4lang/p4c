/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_EBPF_FILTER_EBPFFILTERCODEGEN_H_
#define BACKENDS_EBPF_FILTER_EBPFFILTERCODEGEN_H_

#include <vector>

#include "backends/ebpf/codeGen.h"
#include "backends/ebpf/ebpfControl.h"
#include "backends/ebpf/ebpfTable.h"

namespace P4::EBPF {

/// C code generation for the classic ebpfFilter target. The shared
/// CodeGenInspector rejects loop statements; this inspector implements them.
class FilterCodeGenInspector : public virtual CodeGenInspector {
 protected:
    struct LoopLabels {
        cstring update;
        cstring exit;
    };
    std::vector<LoopLabels> loopLabels;

 public:
    FilterCodeGenInspector(P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : CodeGenInspector(refMap, typeMap) {}

    bool preorder(const IR::ForStatement *s) override;
    bool preorder(const IR::ForInStatement *s) override;
    bool preorder(const IR::BreakStatement *s) override;
    bool preorder(const IR::ContinueStatement *s) override;
};

class FilterControlTranslator : public ControlBodyTranslator, public FilterCodeGenInspector {
 public:
    explicit FilterControlTranslator(const EBPFControl *control)
        : CodeGenInspector(control->program->refMap, control->program->typeMap),
          ControlBodyTranslator(control),
          FilterCodeGenInspector(control->program->refMap, control->program->typeMap) {}
};

class FilterActionTranslator : public ActionTranslationVisitor, public FilterCodeGenInspector {
 public:
    FilterActionTranslator(cstring valueName, const EBPFProgram *program)
        : CodeGenInspector(program->refMap, program->typeMap),
          ActionTranslationVisitor(valueName, program),
          FilterCodeGenInspector(program->refMap, program->typeMap) {}
};

class FilterTable : public EBPFTable {
 protected:
    ActionTranslationVisitor *createActionTranslationVisitor(
        cstring valueName, const EBPFProgram *program) const override {
        return new FilterActionTranslator(valueName, program);
    }

 public:
    FilterTable(const EBPFProgram *program, const IR::TableBlock *table, CodeGenInspector *codeGen)
        : EBPFTable(program, table, codeGen) {}
};

class FilterControl : public EBPFControl {
 public:
    FilterControl(const EBPFProgram *program, const IR::ControlBlock *block,
                  const IR::Parameter *parserHeaders)
        : EBPFControl(program, block, parserHeaders) {}

    ControlBodyTranslator *createControlTranslator() const override {
        return new FilterControlTranslator(this);
    }
    EBPFTable *createTable(const EBPFProgram *program, const IR::TableBlock *table,
                           CodeGenInspector *codeGen) const override {
        return new FilterTable(program, table, codeGen);
    }
};

}  // namespace P4::EBPF

#endif /* BACKENDS_EBPF_FILTER_EBPFFILTERCODEGEN_H_ */
