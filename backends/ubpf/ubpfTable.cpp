// Copyright 2019 Orange
// SPDX-FileCopyrightText: 2019 Orange
//
// SPDX-License-Identifier: Apache-2.0

#include "ubpfTable.h"

#include "backends/ebpf/codeGen.h"
#include "frontends/p4/coreLibrary.h"
#include "frontends/p4/enumInstance.h"
#include "frontends/p4/methodInstance.h"
#include "ir/ir.h"
#include "lib/big_int_util.h"
#include "ubpfControl.h"
#include "ubpfParser.h"
#include "ubpfType.h"

namespace P4::UBPF {

namespace {

class UbpfActionTranslationVisitor : public EBPF::CodeGenInspector {
 protected:
    const UBPFProgram *program;
    const IR::P4Action *action;
    cstring valueName;

 public:
    UbpfActionTranslationVisitor(cstring valueName, const UBPFProgram *program)
        : EBPF::CodeGenInspector(program->refMap, program->typeMap),
          program(program),
          action(nullptr),
          valueName(valueName) {
        CHECK_NULL(program);
    }

    bool preorder(const IR::Member *expression) override {
        cstring name = ""_cs;
        if (expression->expr->is<IR::PathExpression>()) {
            name = expression->expr->to<IR::PathExpression>()->path->name.name;
        }
        auto ei = P4::EnumInstance::resolve(expression, typeMap);
        if (ei == nullptr) {
            visit(expression->expr);
            if (name == program->stdMetadataVar) {
                builder->append("->");
            } else {
                builder->append(".");
            }
        }
        builder->append(expression->member);
        return false;
    }

    bool preorder(const IR::PathExpression *expression) override {
        auto decl = program->refMap->getDeclaration(expression->path, true);
        if (decl->is<IR::Parameter>()) {
            auto param = decl->to<IR::Parameter>();
            bool isParam = action->parameters->getParameter(param->name) == param;
            if (isParam) {
                builder->append(valueName);
                builder->append("->u.");
                cstring name = EBPF::EBPFObject::externalName(action);
                builder->append(name);
                builder->append(".");
                builder->append(expression->path->toString());  // original name
                return false;
            }
        }

        visit(expression->path);
        return false;
    }

    bool preorder(const IR::MethodCallExpression *expression) override {
        auto mi = P4::MethodInstance::resolve(expression, refMap, typeMap);
        auto ef = mi->to<P4::ExternFunction>();
        if (ef != nullptr) {
            if (ef->method->name.name == program->model.drop.name) {
                builder->appendFormat("%v = false", program->control->passVariable);
                return false;
            } else if (ef->method->name.name == program->model.pass.name) {
                builder->appendFormat("%v = true", program->control->passVariable);
                return false;
            } else if (ef->method->name.name == program->model.ubpf_time_get_ns.name) {
                builder->emitIndent();
                builder->append(program->model.ubpf_time_get_ns.name + "()");
                return false;
            }
        }
        program->control->codeGen->preorder(expression);
        return false;
    }

    void convertActionBody(const IR::Vector<IR::StatOrDecl> *body) {
        for (auto s : *body) {
            if (!s->is<IR::Statement>()) {
                continue;
            } else if (auto block = s->to<IR::BlockStatement>()) {
                convertActionBody(&block->components);
                continue;
            } else if (s->is<IR::ReturnStatement>()) {
                break;
            } else if (s->is<IR::ExitStatement>()) {
                break;
            } else if (s->is<IR::EmptyStatement>()) {
                continue;
            } else if (s->is<IR::MethodCallStatement>()) {
                visit(s);
                builder->newline();
            } else {
                visit(s);
            }
        }
    }

    void convertAction() { convertActionBody(&action->body->components); }

    bool preorder(const IR::P4Action *act) override {
        action = act;
        convertAction();
        return false;
    }
};  // UbpfActionTranslationVisitor
}  // namespace

void UBPFTableBase::emitInstance(EBPF::CodeBuilder *builder, EBPF::TableKind tableKind) {
    BUG_CHECK(keyType != nullptr, "Key type of %1% is not set", instanceName);
    BUG_CHECK(valueType != nullptr, "Value type of %1% is not set", instanceName);

    cstring keyTypeStr;
    if (keyType->is<IR::Type_Bits>()) {
        auto tb = keyType->to<IR::Type_Bits>();
        auto scalar = new UBPFScalarType(tb);
        keyTypeStr = scalar->getAsString();
    } else if (keyType->is<IR::Type_StructLike>()) {
        keyTypeStr = cstring("struct ") + keyTypeName.c_str();
    }
    // Key type is not null, but we didn't handle it
    BUG_CHECK(!keyTypeStr.isNullOrEmpty(), "Key type %1% not supported", keyType->toString());

    cstring valueTypeStr;
    if (valueType->is<IR::Type_Bits>()) {
        auto tb = valueType->to<IR::Type_Bits>();
        auto scalar = new UBPFScalarType(tb);
        valueTypeStr = scalar->getAsString();
    } else if (valueType->is<IR::Type_StructLike>()) {
        valueTypeStr = cstring("struct ") + valueTypeName.c_str();
    }
    // Value type is not null, but we didn't handle it
    BUG_CHECK(!valueTypeStr.isNullOrEmpty(), "Value type %1% not supported", valueType->toString());

    builder->target->emitTableDecl(builder, dataMapName, tableKind, keyTypeStr, valueTypeStr, size);
}

UBPFTable::UBPFTable(const UBPFProgram *program, const IR::TableBlock *table,
                     EBPF::CodeGenInspector *codeGen)
    : UBPFTableBase(program, EBPFObject::externalName(table->container), codeGen), table(table) {
    cstring base = instanceName + "_defaultAction";
    defaultActionMapName = program->refMap->newName(base.string_view());

    base = table->container->name.name + "_actions";
    actionEnumName = program->refMap->newName(base.string_view());

    base = instanceName + "_NoAction";
    noActionName = program->refMap->newName(base.string_view());

    keyGenerator = table->container->getKey();
    actionList = table->container->getActionList();

    keyType = new IR::Type_Struct(IR::ID(keyTypeName));
    valueType = new IR::Type_Struct(IR::ID(valueTypeName));

    setTableSize(table);
    setTableKind();

    auto entriesProperty =
        table->container->properties->getProperty(IR::TableProperties::entriesPropertyName);
    if (entriesProperty == nullptr) return;

    if (!entriesProperty->isConstant) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: uBPF target only supports 'const entries'", entriesProperty);
        return;
    }

    constEntries = table->container->getEntries();
}

void UBPFTable::emitInstance(EBPF::CodeBuilder *builder) {
    UBPFTableBase::emitInstance(builder, tableKind);
    builder->target->emitTableDecl(builder, defaultActionMapName, EBPF::TableArray,
                                   program->arrayIndexType, "struct "_cs + valueTypeName, 1);
}

void UBPFTable::setTableKind() {
    // Set table kind to HASH by default
    this->tableKind = EBPF::TableHash;
    if (keyGenerator == nullptr) {
        return;
    }

    EBPF::TableKind tableKind = EBPF::TableHash;
    // If any key field is LPM we will generate an LPM table
    for (auto it : keyGenerator->keyElements) {
        auto mtdecl = program->refMap->getDeclaration(it->matchType->path, true);
        auto matchType = mtdecl->getNode()->to<IR::Declaration_ID>();
        if (matchType->name.name == P4::P4CoreLibrary::instance().lpmMatch.name) {
            if (tableKind == EBPF::TableLPMTrie) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED, "only one LPM field allowed",
                            it->matchType);
                return;
            }
            tableKind = EBPF::TableLPMTrie;
        }
    }
    this->tableKind = tableKind;
}

void UBPFTable::setTableSize(const IR::TableBlock *table) {
    auto properties = table->container->properties->properties;
    this->size = UINT16_MAX;  // Default value 2^16. Next power is too big for ubpf vm.
                              // For instance, 2^17 causes error while loading program.

    auto sz = table->container->getSizeProperty();
    if (sz == nullptr) return;

    auto pConstant = sz->to<IR::Constant>();
    if (pConstant->asInt() <= 0) {
        ::P4::error(ErrorType::ERR_INVALID, "negative size", pConstant);
        return;
    }

    this->size = pConstant->asInt();
    if (this->size > UINT16_MAX) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED, "size too large. Using default value (%2%).",
                    pConstant, UINT16_MAX);
        return;
    }
}

void UBPFTable::emitKeyType(EBPF::CodeBuilder *builder) {
    builder->emitIndent();
    builder->appendFormat("struct %s ", keyTypeName.c_str());
    builder->blockStart();

    EBPF::CodeGenInspector commentGen(program->refMap, program->typeMap);
    commentGen.setBuilder(builder);

    if (keyGenerator != nullptr) {
        // Use this to order elements by size
        std::multimap<size_t, const IR::KeyElement *> ordered;
        for (auto c : keyGenerator->keyElements) {
            auto type = program->typeMap->getType(c->expression);
            auto ebpfType = UBPFTypeFactory::instance->create(type);
            cstring fieldName = c->expression->toString().replace('.', '_');
            if (!ebpfType->is<EBPF::IHasWidth>()) {
                ::P4::error(ErrorType::ERR_INVALID, "%1%: illegal type %2% for key field", c, type);
                return;
            }
            unsigned width = ebpfType->to<EBPF::IHasWidth>()->widthInBits();
            ordered.emplace(width, c);
            keyTypes.emplace(c, ebpfType);
            keyFieldNames.emplace(c, fieldName);
        }

        // Emit key in decreasing order size - this way there will be no gaps
        unsigned key_idx = 0;
        for (auto it = ordered.rbegin(); it != ordered.rend(); ++it) {
            auto c = it->second;
            if (tableKind == EBPF::TableLPMTrie) {
                builder->emitIndent();
                builder->appendFormat("uint32_t prefix_len%d;", key_idx);
                builder->newline();
            }
            auto ebpfType = ::P4::get(keyTypes, c);
            builder->emitIndent();
            cstring fieldName = ::P4::get(keyFieldNames, c);
            ebpfType->declare(builder, fieldName, false);
            builder->append("; /* ");
            c->expression->apply(commentGen);
            builder->append(" */");
            builder->newline();

            auto mtdecl = program->refMap->getDeclaration(c->matchType->path, true);
            auto matchType = mtdecl->getNode()->to<IR::Declaration_ID>();
            if (matchType->name.name != P4::P4CoreLibrary::instance().exactMatch.name &&
                matchType->name.name != P4::P4CoreLibrary::instance().lpmMatch.name)
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET, "Match of type %1% not supported",
                            c->matchType);
            key_idx++;
        }
    }

    builder->blockEnd(false);
    builder->endOfStatement(true);
}

void UBPFTable::emitActionArguments(EBPF::CodeBuilder *builder, const IR::P4Action *action,
                                    cstring name) {
    builder->emitIndent();
    builder->append("struct ");
    builder->blockStart();

    for (auto p : action->parameters->getEnumerator()) {
        builder->emitIndent();
        auto type = UBPFTypeFactory::instance->create(p->type);
        type->declare(builder, p->externalName(), false);
        builder->endOfStatement(true);
    }

    builder->blockEnd(false);
    builder->spc();
    builder->append(name);
    builder->endOfStatement(true);
}

cstring UBPFTable::generateActionName(const IR::P4Action *action) {
    if (action->getName().originalName == P4::P4CoreLibrary::instance().noAction.name) {
        return this->noActionName;
    } else {
        return EBPF::EBPFObject::externalName(action);
    }
}

void UBPFTable::emitActionAssignments(EBPF::CodeBuilder *builder, EBPF::CodeGenInspector &codeGen,
                                      cstring valueName,
                                      const IR::MethodCallExpression *actionCall) {
    CHECK_NULL(actionCall);
    auto mi = P4::MethodInstance::resolve(actionCall, program->refMap, program->typeMap);
    auto ac = mi->to<P4::ActionCall>();
    BUG_CHECK(ac != nullptr, "%1%: expected an action call", actionCall);
    cstring actionName = generateActionName(ac->action);

    builder->emitIndent();
    builder->appendFormat("%s.action = %s", valueName.c_str(), actionName.c_str());
    builder->endOfStatement(true);

    for (auto p : mi->substitution.getParametersInArgumentOrder()) {
        auto arg = mi->substitution.lookup(p);
        auto argType = UBPFTypeFactory::instance->create(p->type);
        bool wide = argType->is<EBPF::EBPFScalarType>() &&
                    !EBPF::EBPFScalarType::generatesScalar(
                        argType->to<EBPF::EBPFScalarType>()->implementationWidthInBits());
        builder->emitIndent();
        if (wide) {
            // Wide values are stored little-endian (byte 0 = LSB): emit reversed bytes.
            const IR::Expression *unwrapped = arg->expression;
            if (auto *cast = unwrapped->to<IR::Cast>()) unwrapped = cast->expr;
            builder->appendFormat("__builtin_memcpy(%s.u.%s.%s, ", valueName.c_str(),
                                  actionName.c_str(), p->externalName().c_str());
            builder->append("(uint8_t[]){");
            if (auto *cst = unwrapped->to<IR::Constant>()) {
                auto *bt = p->type->to<IR::Type_Bits>();
                if (bt == nullptr || bt->width_bits() % 8 != 0) {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                                "%1%: wide const-entry argument must be byte-aligned", p->type);
                } else {
                    cstring hex = EBPF::EBPFInitializerUtils::genHexStr(
                        cst->value & Util::mask(bt->width_bits()), bt->width_bits(), cst);
                    for (size_t i = hex.size(); i > 0; i -= 2)
                        builder->appendFormat("0x%v, ", hex.substr(i - 2, 2));
                }
            } else {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "%1%: wide const-entry arguments must be constants", arg);
            }
            builder->appendFormat("}, %d)", argType->to<EBPF::EBPFScalarType>()->bytesRequired());
        } else {
            builder->appendFormat("%s.u.%s.%s = ", valueName.c_str(), actionName.c_str(),
                                  p->externalName().c_str());
            arg->apply(codeGen);
        }
        builder->endOfStatement(true);
    }
}

void UBPFTable::emitValueType(EBPF::CodeBuilder *builder) {
    // create an enum with tags for all actions
    builder->emitIndent();
    builder->append("enum ");
    builder->append(actionEnumName);
    builder->spc();
    builder->blockStart();

    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->to<IR::P4Action>();
        cstring name = generateActionName(action);
        builder->emitIndent();
        builder->append(name);
        builder->append(",");
        builder->newline();
    }

    builder->blockEnd(false);
    builder->endOfStatement(true);

    // a type-safe union: a struct with a tag and an union
    builder->emitIndent();
    builder->appendFormat("struct %s ", valueTypeName.c_str());
    builder->blockStart();

    builder->emitIndent();
    builder->appendFormat("enum %s action;", actionEnumName.c_str());
    builder->newline();

    builder->emitIndent();
    builder->append("union ");
    builder->blockStart();

    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->to<IR::P4Action>();
        cstring name = generateActionName(action);
        emitActionArguments(builder, action, name);
    }

    builder->blockEnd(false);
    builder->spc();
    builder->appendLine("u;");

    builder->blockEnd(false);
    builder->endOfStatement(true);
}

void UBPFTable::emitTypes(EBPF::CodeBuilder *builder) {
    emitKeyType(builder);
    emitValueType(builder);
}

void UBPFTable::emitKey(EBPF::CodeBuilder *builder, cstring keyName) {
    if (keyGenerator == nullptr) return;
    for (auto c : keyGenerator->keyElements) {
        auto ebpfType = ::P4::get(keyTypes, c);
        cstring fieldName = ::P4::get(keyFieldNames, c);
        CHECK_NULL(fieldName);
        bool memcpy = false;
        EBPF::EBPFScalarType *scalar = nullptr;
        unsigned width = 0;
        if (ebpfType->is<EBPF::EBPFScalarType>()) {
            scalar = ebpfType->to<EBPF::EBPFScalarType>();
            width = scalar->implementationWidthInBits();
            memcpy = !EBPF::EBPFScalarType::generatesScalar(width);
        }

        builder->emitIndent();
        if (memcpy) {
            builder->appendFormat("memcpy(&%s.%s, &", keyName.c_str(), fieldName.c_str());
            codeGen->visit(c->expression);
            builder->appendFormat(", %d)", scalar->bytesRequired());
        } else {
            builder->appendFormat("%s.%s = ", keyName.c_str(), fieldName.c_str());
            codeGen->visit(c->expression);
        }
        builder->endOfStatement(true);
    }
}

void UBPFTable::emitAction(EBPF::CodeBuilder *builder, cstring valueName) {
    builder->emitIndent();
    builder->appendFormat("switch (%s->action) ", valueName.c_str());
    builder->blockStart();

    for (auto a : actionList->actionList) {
        auto adecl = program->refMap->getDeclaration(a->getPath(), true);
        auto action = adecl->getNode()->to<IR::P4Action>();
        builder->emitIndent();
        cstring name = generateActionName(action);
        builder->appendFormat("case %s: ", name.c_str());
        builder->newline();
        builder->emitIndent();
        builder->blockStart();
        builder->emitIndent();

        UbpfActionTranslationVisitor visitor(valueName, program);
        visitor.setBuilder(builder);
        visitor.copySubstitutions(codeGen);

        action->apply(visitor);
        builder->newline();
        builder->blockEnd(true);
        builder->emitIndent();
        builder->appendLine("break;");
    }

    builder->emitIndent();
    builder->appendFormat("default: return %s", builder->target->abortReturnCode().c_str());
    builder->endOfStatement(true);

    builder->blockEnd(true);
}

void UBPFTable::emitInitializer(EBPF::CodeBuilder *builder) {
    const IR::P4Table *t = table->container;
    const IR::Expression *defaultAction = t->getDefaultAction();
    BUG_CHECK(defaultAction->is<IR::MethodCallExpression>(), "%1%: expected an action call",
              defaultAction);
    auto mce = defaultAction->to<IR::MethodCallExpression>();
    auto mi = P4::MethodInstance::resolve(mce, program->refMap, program->typeMap);

    auto defact = t->properties->getProperty(IR::TableProperties::defaultActionPropertyName);
    // uBPF does not support setting default action at compile time.
    // Default action must be set from a control plane and 'const' qualifier
    // does not permit to modify default action by a control plane.
    if (defact->isConstant) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "%1%: uBPF target does not allow 'const default_action'. "
                    "Use `default_action` instead.",
                    defact);
    }
    auto ac = mi->to<P4::ActionCall>();
    BUG_CHECK(ac != nullptr, "%1%: expected an action call", mce);
    auto action = ac->action;

    cstring name = generateActionName(action);
    cstring defaultTable = defaultActionMapName;
    cstring value = name + "_value";

    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("struct %s %s = {}", valueTypeName.c_str(), value.c_str());
    builder->endOfStatement(true);

    EBPF::CodeGenInspector cg(program->refMap, program->typeMap);
    cg.setBuilder(builder);
    emitActionAssignments(builder, cg, value, mce);

    builder->emitIndent();
    builder->appendFormat("INIT_UBPF_TABLE(\"%v\", sizeof(%v), sizeof(%v));", defaultTable,
                          program->zeroKey, value);
    builder->newline();

    builder->emitIndent();
    builder->target->emitTableUpdate(builder, defaultTable, program->zeroKey, "&" + value);
    builder->endOfStatement(true);
    builder->blockEnd(true);

    // Check if there are const entries.
    auto entries = constEntries;
    if (entries == nullptr) return;

    if (!entries->entries.empty()) {
        if (keyGenerator == nullptr || keyGenerator->keyElements.empty()) {
            ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                        "%1%: const entries on tables without keys are not supported by the uBPF "
                        "target",
                        entries);
            constEntries = nullptr;
            return;
        }

        for (auto c : keyGenerator->keyElements) {
            auto mtdecl = program->refMap->getDeclaration(c->matchType->path, true);
            auto matchType = mtdecl->getNode()->checkedTo<IR::Declaration_ID>();
            if (matchType->name.name != P4::P4CoreLibrary::instance().exactMatch.name) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "%1%: const entries with non-exact match keys are not supported by "
                            "the uBPF target",
                            entries);
                constEntries = nullptr;
                return;
            }

            auto ebpfType = ::P4::get(keyTypes, c);
            CHECK_NULL(ebpfType);
            if (!ebpfType->is<EBPF::EBPFScalarType>() ||
                !EBPF::EBPFScalarType::generatesScalar(
                    ebpfType->to<EBPF::EBPFScalarType>()->implementationWidthInBits())) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "%1%: const entries with key type %2% are not supported by the uBPF "
                            "target",
                            c, ebpfType->type);
                constEntries = nullptr;
                return;
            }
        }

        for (auto *e : entries->entries) {
            for (auto *keyExpr : e->getKeys()->components) {
                if (keyExpr->is<IR::Constant>()) continue;
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "%1%: const entries with keysets other than a single constant value "
                            "are not supported by the uBPF target",
                            keyExpr);
                constEntries = nullptr;
                return;
            }
        }
    }

    builder->emitIndent();
    builder->blockStart();
    builder->emitIndent();
    builder->appendFormat("INIT_UBPF_TABLE(\"%v\", sizeof(struct %v), sizeof(struct %v));",
                          dataMapName, keyTypeName, valueTypeName);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("MARK_UBPF_TABLE_CONST(\"%v\");", dataMapName);
    builder->newline();
    builder->blockEnd(true);
}

}  // namespace P4::UBPF
