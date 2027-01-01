/*
 * Copyright (C) 2023 Intel Corporation
 * SPDX-FileCopyrightText: 2023 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_TC_EBPFCODEGEN_H_
#define BACKENDS_TC_EBPFCODEGEN_H_

#include <functional>
#include <set>

#include "backend.h"
#include "tcCodeGen.h"
#include "tcExterns.h"

namespace P4::TC {

using namespace P4::literals;

//  Similar to class PSAEbpfGenerator in backends/ebpf/psa/ebpfPsaGen.h

class PNAEbpfGenerator : public EBPF::EbpfCodeGenerator, public ICastable {
 public:
    EBPF::EBPFPipeline *pipeline;
    const ConvertToBackendIR *tcIR;

    PNAEbpfGenerator(const EbpfOptions &options, std::vector<EBPF::EBPFType *> &ebpfTypes,
                     EBPF::EBPFPipeline *pipeline, const ConvertToBackendIR *tcIR)
        : EBPF::EbpfCodeGenerator(options, ebpfTypes), pipeline(pipeline), tcIR(tcIR) {}

    virtual void emit(EBPF::CodeBuilder *builder) const = 0;
    virtual void emitInstances(EBPF::CodeBuilder *builder) const = 0;
    virtual void emitParser(EBPF::CodeBuilder *builder) const = 0;
    virtual void emitHeader(EBPF::CodeBuilder *builder) const = 0;
    void emitPNAIncludes(EBPF::CodeBuilder *builder) const;
    void emitPreamble(EBPF::CodeBuilder *builder) const override;
    void emitCommonPreamble(EBPF::CodeBuilder *builder) const override;
    void emitInternalStructures(EBPF::CodeBuilder *pBuilder) const override;
    void emitTypes(EBPF::CodeBuilder *builder) const override;
    void emitGlobalHeadersMetadata(EBPF::CodeBuilder *builder) const override;
    void emitPipelineInstances(EBPF::CodeBuilder *builder) const override;
    void emitP4TCFilterFields(EBPF::CodeBuilder *builder) const;
    void emitP4TCActionParam(EBPF::CodeBuilder *builder) const;
    cstring getProgramName() const;

    DECLARE_TYPEINFO(PNAEbpfGenerator);
};

// Similar to class PSAErrorCodesGen in backends/ebpf/psa/ebpfPsaGen.cpp

class PNAErrorCodesGen : public Inspector {
    EBPF::CodeBuilder *builder;

 public:
    explicit PNAErrorCodesGen(EBPF::CodeBuilder *builder) : builder(builder) {}

    bool preorder(const IR::Type_Error *errors) override {
        int id = -1;
        for (auto decl : errors->members) {
            ++id;
            if (decl->srcInfo.isValid()) {
                auto sourceFile = decl->srcInfo.getSourceFile();
                // all the error codes are located in core.p4 file, they are defined in pna.h
                if (sourceFile.endsWith("p4include/core.p4")) continue;
            }

            builder->emitIndent();
            builder->appendFormat("static const ParserError_t %v = %d", decl->name, id);
            builder->endOfStatement(true);

            // type ParserError_t is u8, which can have values from 0 to 255
            if (id > 255) {
                ::P4::error(ErrorType::ERR_OVERLIMIT,
                            "%1%: Reached maximum number of possible errors", decl);
            }
        }
        builder->newline();
        return false;
    }
};

//  Similar to class PSAArchTC in backends/ebpf/psa/ebpfPsaGen.h

class PNAArchTC : public PNAEbpfGenerator {
 public:
    EBPF::XDPHelpProgram *xdp;

    PNAArchTC(const EbpfOptions &options, std::vector<EBPF::EBPFType *> &ebpfTypes,
              EBPF::XDPHelpProgram *xdp, EBPF::EBPFPipeline *pipeline,
              const ConvertToBackendIR *tcIR)
        : PNAEbpfGenerator(options, ebpfTypes, pipeline, tcIR), xdp(xdp) {}

    void emit(EBPF::CodeBuilder *builder) const override;
    void emitParser(EBPF::CodeBuilder *builder) const override;
    void emitHeader(EBPF::CodeBuilder *builder) const override;
    virtual void emitHeaderIncludes(EBPF::CodeBuilder *builder) const;
    virtual void emitHeaderDefs(EBPF::CodeBuilder *builder) const;
    void emitInstances(EBPF::CodeBuilder *builder) const override;
    void emitGlobalFunctions(EBPF::CodeBuilder *builder) const;

    DECLARE_TYPEINFO(PNAArchTC);
};

// A parser region emitted as a non-inlined helper by the tc backend.
struct ParserOutlineRegion {
    cstring helperName;
    cstring startState;
    cstring endState;
    cstring boundField;
    unsigned boundValue = 0;
    cstring localField;
    cstring localName;
    // Labels inside the helper. They are allocated with the program's name
    // generator, because parser states are emitted as labels too and a state
    // named like one of these would otherwise collide with it.
    cstring doneLabel;
    cstring noMatchLabel;
    unsigned localMax = 0;
    unsigned offsetMax = 0;
    bool offsetMaxSet = false;
    bool noHdr = false;
    std::set<cstring> states;
    // Parser-local extern instances used only inside this region. The
    // helper gets its own instance, so their names are registered for the
    // duration of the region's emission.
    std::vector<cstring> instances;
};

class TCIngressPipelinePNA : public EBPF::TCIngressPipeline {
    const TCOptions &tcOptions;

 public:
    TCIngressPipelinePNA(cstring name, const EbpfOptions &options, const TCOptions &tcOptions,
                         P4::ReferenceMap *refMap, P4::TypeMap *typeMap)
        : EBPF::TCIngressPipeline(name, options, refMap, typeMap), tcOptions(tcOptions) {}

    void emit(EBPF::CodeBuilder *builder) override;
    void emitLocalVariables(EBPF::CodeBuilder *builder) override;
    void emitParserOutline(EBPF::CodeBuilder *builder);
    void emitCPUMAPInitializers(EBPF::CodeBuilder *builder) override;
    void emitGlobalMetadataInitializer(EBPF::CodeBuilder *builder) override;
    void emitTrafficManager(EBPF::CodeBuilder *builder) override;

    // True while the prologue of an outlining helper is emitted. The helper
    // runs a fragment of the parser body, so it declares only the locals its
    // region can reach.
    bool emittingOutlineHelper = false;

    DECLARE_TYPEINFO(TCIngressPipelinePNA, EBPF::TCIngressPipeline);
};

class PnaStateTranslationVisitor : public EBPF::PsaStateTranslationVisitor,
                                   public PnaCodeGenInspector {
 public:
    explicit PnaStateTranslationVisitor(P4::ReferenceMap *refMap, P4::TypeMap *typeMap,
                                        EBPF::EBPFPsaParser *prsr)
        : EBPF::CodeGenInspector(refMap, typeMap),
          EBPF::PsaStateTranslationVisitor(refMap, typeMap, prsr),
          PnaCodeGenInspector(refMap, typeMap) {}

    bool preorder(const IR::Member *expression) override;
    bool preorder(const IR::ParserState *parserState) override;
    bool preorder(const IR::PathExpression *path) override;
    /// Emit a PNA-specific member access and return true when handled.
    bool emitPnaMember(EBPF::CodeBuilder *builder, const IR::Member *m) const;
    mutable bool extractedVarbit = false;
    // Set while the visitor emits the states of an outlining helper. The helper
    // owns a private copy of its region's cached metadata field and of its
    // extern instances, so name resolution follows the region.
    const ParserOutlineRegion *outlineRegion = nullptr;

 protected:
    unsigned int compileExtractVarbits(const IR::Expression *, const IR::StructField *,
                                       unsigned int, EBPF::EBPFType *, const IR::Expression *);
    unsigned int compileExtractField(const IR::Expression *, const IR::StructField *, unsigned int,
                                     EBPF::EBPFType *, const IR::Expression *);
    void compileLookahead(const IR::Expression *destination) override;
    bool preorder(const IR::SelectCase *selectCase) override;
    bool preorder(const IR::SelectExpression *expression) override;
    bool preorder(const IR::AssignmentStatement *statement) override;
    void processMethod(const P4::ExternMethod *method) override;
    void compileExtract(const IR::Expression *dest, const IR::Expression *varsize = 0);
};

class EBPFPnaParser : public EBPF::EBPFPsaParser {
 public:
    std::vector<ParserOutlineRegion> outlineRegions;
    std::set<cstring> outlinedStates;
    // Instances listed in a region's helper. Every use of them is inside that
    // helper, so the parser body must not declare a second copy.
    std::set<cstring> outlinedInstances;
    bool emittingHelperInstance = false;

    /// The state HandleNoMatch adds to a select without a default case: a
    /// verify(false, error.NoMatch) followed by transition reject.
    bool isNoMatchState(cstring name) const;

    bool setOutlineRange(cstring helper, cstring start, cstring end);
    void setOutlineBound(cstring field, unsigned value) {
        if (!outlineRegions.empty()) {
            outlineRegions.back().boundField = field;
            outlineRegions.back().boundValue = value;
        }
    }
    void setOutlineLocal(cstring field, cstring name, unsigned max) {
        if (!outlineRegions.empty()) {
            outlineRegions.back().localField = field;
            outlineRegions.back().localName = name;
            outlineRegions.back().localMax = max;
        }
    }
    void setOutlineOffsetMax(unsigned max) {
        for (auto &region : outlineRegions) {
            region.offsetMax = max;
            region.offsetMaxSet = true;
        }
    }
    void setOutlineNoHdr() {
        if (!outlineRegions.empty()) outlineRegions.back().noHdr = true;
    }
    bool hasOutline() const { return !outlineRegions.empty(); }
    const ParserOutlineRegion *getOutlineRegion(cstring start) const {
        for (auto &region : outlineRegions)
            if (region.startState == start) return &region;
        return nullptr;
    }

    EBPFPnaParser(const EBPF::EBPFProgram *program, const IR::ParserBlock *block,
                  const P4::TypeMap *typeMap);
    void emit(EBPF::CodeBuilder *builder) override;
    void emitRejectState(EBPF::CodeBuilder *) override;
    void emitDeclaration(EBPF::CodeBuilder *builder, const IR::Declaration *decl) override;

    DECLARE_TYPEINFO(EBPFPnaParser, EBPF::EBPFPsaParser);
};

class EBPFTablePNA : public EBPF::EBPFTablePSA {
 protected:
    EBPF::ActionTranslationVisitor *createActionTranslationVisitor(cstring valueName,
                                                                   const EBPF::EBPFProgram *program,
                                                                   const IR::P4Action *action,
                                                                   bool isDefaultAction) const;
    void validateKeys() const override;
    void initDirectCounters();
    void initDirectMeters();
    const ConvertToBackendIR *tcIR;

 public:
    EBPFTablePNA(const EBPF::EBPFProgram *program, const IR::TableBlock *table,
                 EBPF::CodeGenInspector *codeGen, const ConvertToBackendIR *tcIR)
        : EBPF::EBPFTablePSA(program, table, codeGen), tcIR(tcIR) {
        initDirectCounters();
        initDirectMeters();
    }
    void emitInitializer(EBPF::CodeBuilder *builder) override;
    void emitDefaultActionStruct(EBPF::CodeBuilder *builder);
    void emitKeyType(EBPF::CodeBuilder *builder) override;
    void emitValueType(EBPF::CodeBuilder *builder) override;
    void emitValueStructStructure(EBPF::CodeBuilder *builder) override;
    void emitActionArguments(EBPF::CodeBuilder *builder, const IR::P4Action *action, cstring name);
    void emitKeyPNA(EBPF::CodeBuilder *builder, cstring keyName);
    bool isMatchTypeSupported(const IR::Declaration_ID *matchType) override {
        if (matchType->name.name == "range" || matchType->name.name == "rangelist" ||
            matchType->name.name == "optional")
            return 1;
        return EBPF::EBPFTable::isMatchTypeSupported(matchType);
    }
    void emitAction(EBPF::CodeBuilder *builder, cstring valueName,
                    cstring actionRunVariable) override;
    void emitValueActionIDNames(EBPF::CodeBuilder *builder) override;
    cstring p4ActionToActionIDName(const IR::P4Action *action) const;

    DECLARE_TYPEINFO(EBPFTablePNA, EBPF::EBPFTablePSA);
};

class IngressDeparserPNA;

class DeparserBodyTranslatorPNA : public EBPF::DeparserBodyTranslatorPSA,
                                  public PnaCodeGenInspector {
 public:
    explicit DeparserBodyTranslatorPNA(const IngressDeparserPNA *deparser);

    void processFunction(const P4::ExternFunction *function) override;
    bool preorder(const IR::AssignmentStatement *a) override;
};

class IngressDeparserPNA : public EBPF::EBPFDeparserPSA {
    const TCOptions &tcOptions;

 public:
    mutable bool touched_skb_metadata;

    IngressDeparserPNA(const EBPF::EBPFProgram *program, const IR::ControlBlock *control,
                       const IR::Parameter *parserHeaders, const IR::Parameter *istd,
                       const TCOptions &tcOptions)
        : EBPF::EBPFDeparserPSA(program, control, parserHeaders, istd),
          tcOptions(tcOptions),
          touched_skb_metadata(false) {
        codeGen = new DeparserBodyTranslatorPNA(this);
    }

    bool addExternDeclaration = false;
    bool headersOutlined = false;
    std::string outlinedHeaderCode;
    std::map<cstring, cstring> outlinedHelperNames;
    bool build() override;
    void emit(EBPF::CodeBuilder *builder) override;
    void outlineDeparserHeaders(EBPF::CodeBuilder *builder);
    void emitPreDeparser(EBPF::CodeBuilder *builder) override;
    void emitDeclaration(EBPF::CodeBuilder *builder, const IR::Declaration *decl) override;

    void emitExternDefinition(EBPF::CodeBuilder *builder) {
        if (addExternDeclaration) {
            builder->emitIndent();
            builder->appendLine("struct p4tc_ext_bpf_params ext_params = {};");
        }
    }
    DECLARE_TYPEINFO(IngressDeparserPNA, EBPF::EBPFDeparserPSA);
};

// Similar to class ConvertToEbpfPSA in backends/ebpf/psa/ebpfPsaGen.h

class ConvertToEbpfPNA : public Transform {
    const EbpfOptions &options;
    const TCOptions &tcOptions;
    P4::TypeMap *typemap;
    P4::ReferenceMap *refmap;
    const PNAEbpfGenerator *ebpf_program;
    const ConvertToBackendIR *tcIR;

 public:
    ConvertToEbpfPNA(const EbpfOptions &options, const TCOptions &tcOptions,
                     P4::ReferenceMap *refmap, P4::TypeMap *typemap, const ConvertToBackendIR *tcIR)
        : options(options),
          tcOptions(tcOptions),
          typemap(typemap),
          refmap(refmap),
          ebpf_program(nullptr),
          tcIR(tcIR) {}

    const PNAEbpfGenerator *build(const IR::ToplevelBlock *prog);
    const IR::Node *preorder(IR::ToplevelBlock *p) override;
    const PNAEbpfGenerator *getEBPFProgram() { return ebpf_program; }
};

// Similar to class ConvertToEbpfPipeline in backends/ebpf/psa/ebpfPsaGen.h

class ConvertToEbpfPipelineTC : public Inspector {
    const cstring name;
    const EBPF::pipeline_type type;
    const EbpfOptions &options;
    const TCOptions &tcOptions;
    const IR::ParserBlock *parserBlock;
    const IR::ControlBlock *controlBlock;
    const IR::ControlBlock *deparserBlock;
    P4::TypeMap *typemap;
    P4::ReferenceMap *refmap;
    EBPF::EBPFPipeline *pipeline;
    const ConvertToBackendIR *tcIR;
    std::vector<EBPF::EBPFType *> ebpfTypes;

 public:
    ConvertToEbpfPipelineTC(cstring name, EBPF::pipeline_type type, const EbpfOptions &options,
                            const TCOptions &tcOptions, const IR::ParserBlock *parserBlock,
                            const IR::ControlBlock *controlBlock,
                            const IR::ControlBlock *deparserBlock, P4::ReferenceMap *refmap,
                            P4::TypeMap *typemap, const ConvertToBackendIR *tcIR,
                            std::vector<EBPF::EBPFType *> ebpfTypes)
        : name(name),
          type(type),
          options(options),
          tcOptions(tcOptions),
          parserBlock(parserBlock),
          controlBlock(controlBlock),
          deparserBlock(deparserBlock),
          typemap(typemap),
          refmap(refmap),
          pipeline(nullptr),
          tcIR(tcIR),
          ebpfTypes(ebpfTypes) {}

    bool preorder(const IR::PackageBlock *block) override;
    EBPF::EBPFPipeline *getEbpfPipeline() { return pipeline; }
};

// Similar to class ConvertToEBPFParserPSA in backends/ebpf/psa/ebpfPsaGen.h

class ConvertToEBPFParserPNA : public Inspector {
    EBPF::EBPFProgram *program;
    P4::TypeMap *typemap;
    TC::EBPFPnaParser *parser;

 public:
    ConvertToEBPFParserPNA(EBPF::EBPFProgram *program, P4::TypeMap *typemap)
        : program(program), typemap(typemap), parser(nullptr) {}

    bool preorder(const IR::ParserBlock *prsr) override;
    bool preorder(const IR::P4ValueSet *pvs) override;
    EBPF::EBPFParser *getEBPFParser() { return parser; }
};

class EBPFControlPNA : public EBPF::EBPFControlPSA {
 public:
    bool addExternDeclaration = false;
    std::map<cstring, EBPFRegisterPNA *> pna_registers;
    std::map<cstring, EBPFHashPNA *> pna_hashes;
    std::map<cstring, EBPFRandomPNA *> pna_randoms;

    mutable bool touched_skb_metadata;

    EBPFControlPNA(const EBPF::EBPFProgram *program, const IR::ControlBlock *control,
                   const IR::Parameter *parserHeaders)
        : EBPF::EBPFControlPSA(program, control, parserHeaders), touched_skb_metadata(false) {}

    EBPFRegisterPNA *getRegister(cstring name) const {
        auto result = ::P4::get(pna_registers, name);
        BUG_CHECK(result != nullptr, "No register named %1%", name);
        return result;
    }
    EBPFHashPNA *getHash(cstring name) const {
        auto result = ::P4::get(pna_hashes, name);
        return result;
    }
    EBPFRandomPNA *getRandom(cstring name) const {
        auto result = ::P4::get(pna_randoms, name);
        return result;
    }
    void emitExternDefinition(EBPF::CodeBuilder *builder) {
        if (addExternDeclaration) {
            builder->emitIndent();
            builder->appendLine("struct p4tc_ext_bpf_params ext_params = {};");
            builder->emitIndent();
            builder->appendLine("struct p4tc_ext_bpf_val ext_val = {};");
            builder->emitIndent();
            builder->appendLine("struct p4tc_ext_bpf_val *ext_val_ptr;");
        }
    }
    void emitTableTypes(EBPF::CodeBuilder *builder) { EBPF::EBPFControl::emitTableTypes(builder); }
    void emit(EBPF::CodeBuilder *builder);
};

// Similar to class ConvertToEBPFControlPSA in backends/ebpf/psa/ebpfPsaGen.h

class ConvertToEBPFControlPNA : public Inspector {
    EBPF::EBPFProgram *program;
    EBPF::pipeline_type type;
    EBPFControlPNA *control;

    const IR::Parameter *parserHeaders;
    P4::ReferenceMap *refmap;

    const ConvertToBackendIR *tcIR;

 public:
    ConvertToEBPFControlPNA(EBPF::EBPFProgram *program, const IR::Parameter *parserHeaders,
                            P4::ReferenceMap *refmap, EBPF::pipeline_type type,
                            const ConvertToBackendIR *tcIR)
        : program(program),
          type(type),
          control(nullptr),
          parserHeaders(parserHeaders),
          refmap(refmap),
          tcIR(tcIR) {}

    bool preorder(const IR::TableBlock *) override;
    bool preorder(const IR::ControlBlock *) override;
    bool preorder(const IR::Declaration_Variable *) override;
    bool preorder(const IR::Member *m) override;
    bool preorder(const IR::IfStatement *a) override;
    bool preorder(const IR::ExternBlock *instance) override;
    bool checkPnaTimestampMem(const IR::Member *m);
    EBPFControlPNA *getEBPFControl() { return control; }
};

// Similar to class ConvertToEBPFDeparserPSA in backends/ebpf/psa/ebpfPsaGen.h

class ConvertToEBPFDeparserPNA : public Inspector {
    const TCOptions &tcOptions;
    EBPF::EBPFProgram *program;
    const IR::Parameter *parserHeaders;
    const IR::Parameter *istd;
    const ConvertToBackendIR *tcIR;
    std::vector<EBPF::EBPFType *> ebpfTypes;
    TC::IngressDeparserPNA *deparser;

 public:
    ConvertToEBPFDeparserPNA(EBPF::EBPFProgram *program, const IR::Parameter *parserHeaders,
                             const IR::Parameter *istd, const ConvertToBackendIR *tcIR,
                             std::vector<EBPF::EBPFType *> ebpfTypes, const TCOptions &tcOptions)
        : tcOptions(tcOptions),
          program(program),
          parserHeaders(parserHeaders),
          istd(istd),
          tcIR(tcIR),
          ebpfTypes(ebpfTypes),
          deparser(nullptr) {}

    bool preorder(const IR::ControlBlock *) override;
    bool preorder(const IR::Declaration_Instance *) override;
    EBPF::EBPFDeparserPSA *getEBPFDeparser() { return deparser; }
};

// Similar to class ControlBodyTranslatorPSA in backends/ebpf/psa/ebpfPsaControl.h

class ControlBodyTranslatorPNA : public EBPF::ControlBodyTranslator, public PnaCodeGenInspector {
 public:
    const ConvertToBackendIR *tcIR;
    const EBPF::EBPFTablePSA *table;
    /* The left hand side a data-plane create is reporting its status to, or
     * nullptr while the create is emitted as a plain statement. */
    const IR::Expression *addEntryResult = nullptr;
    /* The left hand side a keyed read or keyed expiry write is reporting its
     * status to, or nullptr while the call is emitted as a plain statement. */
    const IR::Expression *keyedEntryResult = nullptr;
    explicit ControlBodyTranslatorPNA(const EBPFControlPNA *control);
    explicit ControlBodyTranslatorPNA(const EBPFControlPNA *control,
                                      const ConvertToBackendIR *tcIR);
    explicit ControlBodyTranslatorPNA(const EBPFControlPNA *control, const ConvertToBackendIR *tcIR,
                                      const EBPF::EBPFTablePSA *table);
    void processFunction(const P4::ExternFunction *function) override;
    void processApply(const P4::ApplyMethod *method) override;
    virtual cstring getParamName(const IR::PathExpression *);
    bool preorder(const IR::AssignmentStatement *a) override;
    void processMethod(const P4::ExternMethod *method) override;
    bool preorder(const IR::Member *) override;
    bool IsTableAddOnMiss(const IR::P4Table *table);
    const IR::P4Action *FindTableAction(cstring actionName, cstring externName, bool addOnMiss);
    const IR::P4Action *GetAddOnMissHitAction(cstring actionName, cstring externName);
    void ValidateAddOnMissMissAction(const IR::P4Action *act, cstring externName);
    /* Emit "if (<condition>) {" for a conditional extern call. */
    void beginExternCondition(const IR::Expression *condition);
    /* Warn when the enclosing table is not exact-match, which is the one shape
     * whose entries the target lets an expiry update move. */
    void warnNonExactExpireTime(const P4::ExternFunction *call);
    /* The action of the enclosing table that actionName names, or nullptr after
     * reporting why no action answers to that name. */
    const IR::P4Action *GetTableAction(cstring actionName, cstring externName);
    /* The name a table key element is known by, for the structural match a
     * keyed extern's key argument must satisfy. Empty when the element is an
     * expression that has no field name, in which case only its position and
     * type are checked. */
    static cstring KeyElementName(const IR::KeyElement *key);
    void emitEntryFieldCopy(const EBPF::EBPFScalarType *scalar, cstring srcOrder, cstring dstOrder,
                            bool srcIsStorage, const std::function<void()> &emitDst,
                            const std::function<void()> &emitSrc);
    /* Emit the declaration and filling of a key struct of the enclosing
     * table's key type from a value of the caller's key struct type. */
    void emitKeyFromStruct(cstring keyname, const IR::Expression *keyExpr, unsigned tblId);
    /* Report the named action's parameter values for the entry the caller's key
     * names, without running the action. */
    void emitReadEntryByKey(const IR::P4Action *action, const IR::Expression *keyExpr,
                            const IR::Expression *actionParams);
    /* Move the entry the caller's key names to another expire-time profile. */
    void emitSetEntryExpireTimeByKey(const IR::Expression *keyExpr,
                                     const IR::Expression *expireTimeProfileId);
    /* Replace the value of the entry the caller's key names: the named action,
     * its parameters and its expire-time profile. */
    void emitWriteEntryByKey(const IR::P4Action *action, const IR::Expression *keyExpr,
                             const IR::Expression *actionParams,
                             const IR::Expression *expireTimeProfileId);
    /* Move the matched entry to another expire-time profile. The update call is
     * emitted without a trailing semicolon, so the caller can end the statement
     * or close a block around it. */
    void emitSetEntryExpireTime(const IR::Expression *expireTimeProfileId);
    /* Emit the create that add_entry and add_entry_if share. scopeOpened says a
     * block around the create's declarations is already open. */
    void emitAddEntry(cstring actionName, const IR::Expression *actionParams,
                      const IR::Expression *expireTimeProfileId, cstring externName,
                      bool scopeOpened);
    bool arithCommon(const IR::Operation_Binary *, const char *, const char *);
    bool sarithCommon(const IR::Operation_Binary *, const char *);
    bool preorder(const IR::Concat *) override;
    bool preorder(const IR::Add *) override;
    bool preorder(const IR::Sub *) override;
    bool preorder(const IR::Mul *) override;
    bool preorder(const IR::Cast *) override;
    bool preorder(const IR::Neg *) override;
    bool preorder(const IR::Cmpl *) override;
    bool preorder(const IR::Shl *) override;
    bool preorder(const IR::Shr *) override;
    bool preorder(const IR::Equ *) override;
    bool preorder(const IR::Neq *) override;
    bool preorder(const IR::Lss *) override;
    bool preorder(const IR::Leq *) override;
    bool preorder(const IR::Grt *) override;
    bool preorder(const IR::Geq *) override;
    bool preorder(const IR::BAnd *) override;
    bool preorder(const IR::BOr *) override;
    bool preorder(const IR::BXor *) override;
    bool preorder(const IR::AddSat *) override;
    bool preorder(const IR::SubSat *) override;
    bool preorder(const IR::Constant *) override;
    bool bigXSmallMul(const IR::Expression *, const IR::Constant *);
    bool isNetworkOrder(const IR::Expression *);
    void visitHostOrder(const IR::Expression *);
};

// Similar to class ActionTranslationVisitorPSA in backends/ebpf/psa/ebpfPsaControl.h

class ActionTranslationVisitorPNA : public EBPF::ActionTranslationVisitor,
                                    public ControlBodyTranslatorPNA {
 protected:
    const EBPF::EBPFTablePSA *table;
    bool isDefaultAction;

 public:
    const ConvertToBackendIR *tcIR;
    ActionTranslationVisitorPNA(const EBPF::EBPFProgram *program, cstring valueName,
                                const EBPF::EBPFTablePSA *table, const ConvertToBackendIR *tcIR,
                                const IR::P4Action *act, bool isDefaultAction);
    bool preorder(const IR::PathExpression *pe) override;
    bool isActionParameter(const IR::Expression *expression) const;
    void processMethod(const P4::ExternMethod *method) override;

    cstring getParamInstanceName(const IR::Expression *expression) const override;
    cstring getParamName(const IR::PathExpression *) override;
};

// Similar to class DeparserHdrEmitTranslator  in backends/ebpf/ebpfDeparser.h

class DeparserHdrEmitTranslatorPNA : public EBPF::DeparserPrepareBufferTranslator,
                                     public PnaCodeGenInspector {
 protected:
    const EBPF::EBPFDeparser *deparser;

 public:
    bool in_var = false;
    mutable bool hasVarbit = false;
    explicit DeparserHdrEmitTranslatorPNA(const EBPF::EBPFDeparser *deparser);

    void processMethod(const P4::ExternMethod *method) override;
    bool preorder(const IR::BlockStatement *s) override;
    bool preorder(const IR::MethodCallStatement *s) override;
    void emitField(EBPF::CodeBuilder *builder, cstring field, const IR::Expression *hdrExpr,
                   unsigned alignment, EBPF::EBPFType *type, bool isMAC);
};

class SizeScanner : public EBPF::DeparserPrepareBufferTranslator, public PnaCodeGenInspector {
 protected:
    const EBPF::EBPFDeparser *deparser;

 public:
    explicit SizeScanner(const EBPF::EBPFDeparser *deparser);

    void processMethod(const P4::ExternMethod *method) override;
    bool preorder(const IR::BlockStatement *s) override;
    bool preorder(const IR::MethodCallStatement *) override;
};

class EBPFHashAlgorithmTypeFactoryPNA : public EBPF::EBPFHashAlgorithmTypeFactoryPSA {
 public:
    static EBPFHashAlgorithmTypeFactoryPNA *instance() {
        static EBPFHashAlgorithmTypeFactoryPNA factory;
        return &factory;
    }

    EBPF::EBPFHashAlgorithmPSA *create(int type, const EBPF::EBPFProgram *program, cstring name);
};

class EBPFChecksumAlgorithmTypeFactoryPNA : public EBPF::EBPFHashAlgorithmTypeFactoryPSA {
 public:
    static EBPFChecksumAlgorithmTypeFactoryPNA *instance() {
        static EBPFChecksumAlgorithmTypeFactoryPNA factory;
        return &factory;
    }

    EBPF::EBPFHashAlgorithmPSA *create(int type, const EBPF::EBPFProgram *program, cstring name);
};

}  // namespace P4::TC

#endif /* BACKENDS_TC_EBPFCODEGEN_H_ */
