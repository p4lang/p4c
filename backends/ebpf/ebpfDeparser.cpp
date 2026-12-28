// SPDX-FileCopyrightText: 2022 Open Networking Foundation
// SPDX-FileCopyrightText: 2022 Orange
//
// SPDX-License-Identifier: Apache-2.0

#include "ebpfDeparser.h"

#include <algorithm>

namespace P4::EBPF {

DeparserBodyTranslator::DeparserBodyTranslator(const EBPFDeparser *deparser)
    : CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      ControlBodyTranslator(deparser),
      deparser(deparser) {
    setName("DeparserBodyTranslator");
}

bool DeparserBodyTranslator::preorder(const IR::MethodCallExpression *expression) {
    auto mi = P4::MethodInstance::resolve(expression, control->program->refMap,
                                          control->program->typeMap);
    auto ext = mi->to<P4::ExternMethod>();
    if (ext != nullptr) {
        // We skip headers emit processing which is handled by DeparserHdrEmitTranslator
        if (ext->method->name.name == p4lib.packetOut.emit.name) return false;
    }

    return ControlBodyTranslator::preorder(expression);
}

namespace {

class EmitFinder : public Inspector {
 public:
    bool found = false;
    bool preorder(const IR::MethodCallExpression *mce) override {
        auto method = mce->method;
        if (auto mem = method->to<IR::Member>()) {
            if (mem->member.name == P4::P4CoreLibrary::instance().packetOut.emit.name) {
                found = true;
            }
        }
        return !found;
    }
};

static bool hasEmitInBlock(const IR::Node *node) {
    EmitFinder finder;
    node->apply(finder);
    return finder.found;
}

}  // namespace

bool DeparserBodyTranslator::preorder(const IR::IfStatement *ifstmt) {
    // Skip if-blocks containing only emit calls -- they are handled by
    // DeparserHdrEmitTranslator. Delegate everything else to ControlBodyTranslator.
    if (!hasEmitInBlock(ifstmt)) {
        return ControlBodyTranslator::preorder(ifstmt);
    }

    // Check if there are any non-emit statements in the if-block.
    auto hasNonEmitStmts = [this](const IR::Node *node) -> bool {
        auto block = node->to<IR::BlockStatement>();
        if (block) {
            for (auto stmt : block->components) {
                if (auto mcs = stmt->to<IR::MethodCallStatement>()) {
                    auto mi = P4::MethodInstance::resolve(mcs->methodCall, control->program->refMap,
                                                          control->program->typeMap);
                    auto ext = mi->to<P4::ExternMethod>();
                    if (ext && ext->method->name.name == p4lib.packetOut.emit.name) {
                        continue;
                    }
                    return true;
                } else if (!stmt->is<IR::BlockStatement>()) {
                    return true;
                }
            }
            return false;
        }
        if (auto mcs = node->to<IR::MethodCallStatement>()) {
            auto mi = P4::MethodInstance::resolve(mcs->methodCall, control->program->refMap,
                                                  control->program->typeMap);
            auto ext = mi->to<P4::ExternMethod>();
            return !(ext && ext->method->name.name == p4lib.packetOut.emit.name);
        }
        return true;
    };

    bool trueHasNonEmit = hasNonEmitStmts(ifstmt->ifTrue);
    bool falseHasNonEmit = (ifstmt->ifFalse != nullptr) && hasNonEmitStmts(ifstmt->ifFalse);

    if (trueHasNonEmit || falseHasNonEmit) {
        return ControlBodyTranslator::preorder(ifstmt);
    }

    return false;
}

DeparserPrepareBufferTranslator::DeparserPrepareBufferTranslator(const EBPFDeparser *deparser)
    : CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      ControlBodyTranslator(deparser),
      deparser(deparser) {
    setName("DeparserPrepareBufferTranslator");
}

bool DeparserPrepareBufferTranslator::preorder(const IR::BlockStatement *s) {
    for (auto a : s->components) {
        if (a->is<IR::MethodCallStatement>() || a->is<IR::IfStatement>()) {
            visit(a);
        }
    }

    return false;
}

bool DeparserPrepareBufferTranslator::preorder(const IR::IfStatement *ifstmt) {
    if (!hasEmitInBlock(ifstmt)) return false;

    builder->emitIndent();
    builder->append("if (");
    ifstmt->condition->apply(*deparser->codeGen);
    builder->append(") ");
    builder->blockStart();
    visit(ifstmt->ifTrue);
    builder->blockEnd(true);
    if (ifstmt->ifFalse != nullptr) {
        builder->emitIndent();
        builder->append("else ");
        builder->blockStart();
        visit(ifstmt->ifFalse);
        builder->blockEnd(true);
    }
    return false;
}

bool DeparserPrepareBufferTranslator::preorder(const IR::MethodCallStatement *s) {
    auto mce = s->methodCall;
    auto mi = P4::MethodInstance::resolve(mce, control->program->refMap, control->program->typeMap);
    auto ext = mi->to<P4::ExternMethod>();
    if (ext != nullptr && ext->method->name.name == p4lib.packetOut.emit.name) {
        visit(mce);
    }
    return false;
}

bool DeparserPrepareBufferTranslator::preorder(const IR::MethodCallExpression *expression) {
    auto mi = P4::MethodInstance::resolve(expression, control->program->refMap,
                                          control->program->typeMap);
    auto ext = mi->to<P4::ExternMethod>();
    if (ext != nullptr) {
        processMethod(ext);
        return false;
    }

    return false;
}

void DeparserPrepareBufferTranslator::processMethod(const P4::ExternMethod *method) {
    if (method->method->name.name == p4lib.packetOut.emit.name) {
        auto decl = method->object;
        if (decl == deparser->packet_out) {
            if (method->expr->arguments->size() != 1) {
                ::P4::error(ErrorType::ERR_MODEL,
                            "Not enough arguments to emit() method, exactly 1 required");
            }

            auto expr = method->expr->arguments->at(0)->expression;
            auto exprType = deparser->program->typeMap->getType(expr);
            auto headerToEmit = exprType->to<IR::Type_Header>();
            if (headerToEmit == nullptr) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "Cannot emit a non-header type %1%", expr);
                return;
            }

            unsigned width = headerToEmit->width_bits();
            builder->emitIndent();
            builder->append("if (");
            this->visit(expr);
            builder->append(".ebpf_valid) ");
            builder->blockStart();
            builder->emitIndent();
            builder->appendFormat("%s += %d;", this->deparser->outerHdrLengthVar.c_str(), width);
            builder->newline();
            builder->blockEnd(true);
        }
    }
}

DeparserHdrEmitTranslator::DeparserHdrEmitTranslator(const EBPFDeparser *deparser)
    : CodeGenInspector(deparser->program->refMap, deparser->program->typeMap),
      DeparserPrepareBufferTranslator(deparser),
      deparser(deparser) {
    setName("DeparserHdrEmitTranslator");
}

bool DeparserHdrEmitTranslator::preorder(const IR::IfStatement *ifstmt) {
    if (!hasEmitInBlock(ifstmt)) return false;

    builder->emitIndent();
    builder->append("if (");
    ifstmt->condition->apply(*deparser->codeGen);
    builder->append(") ");
    builder->blockStart();
    visit(ifstmt->ifTrue);
    builder->blockEnd(true);
    if (ifstmt->ifFalse != nullptr) {
        builder->emitIndent();
        builder->append("else ");
        builder->blockStart();
        visit(ifstmt->ifFalse);
        builder->blockEnd(true);
    }
    return false;
}

bool DeparserHdrEmitTranslator::preorder(const IR::MethodCallExpression *expression) {
    auto mi = P4::MethodInstance::resolve(expression, control->program->refMap,
                                          control->program->typeMap);
    auto ext = mi->to<P4::ExternMethod>();
    if (ext != nullptr) {
        processMethod(ext);
        return false;
    }
    return CodeGenInspector::preorder(expression);
}

void DeparserHdrEmitTranslator::processMethod(const P4::ExternMethod *method) {
    // This method handles packet_out.emit() only and is intended to skip other externs
    if (method->method->name.name == p4lib.packetOut.emit.name) {
        auto decl = method->object;
        if (decl == deparser->packet_out) {
            auto expr = method->expr->arguments->at(0)->expression;
            auto exprType = deparser->program->typeMap->getType(expr);
            auto headerToEmit = exprType->to<IR::Type_Header>();
            if (headerToEmit == nullptr) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "Cannot emit a non-header type %1%", expr);
            }

            cstring msgStr;
            builder->emitIndent();
            builder->append("if (");
            this->visit(expr);
            builder->append(".ebpf_valid) ");
            builder->blockStart();
            auto program = deparser->program;
            // We expect all headers to start on a byte boundary.
            unsigned width = headerToEmit->width_bits();
            if ((width % 8) != 0) {
                ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                            "Header %1% size %2% is not a multiple of 8 bits.", expr, width);
                return;
            }
            msgStr = absl::StrFormat("Deparser: emitting header %s", expr->toString().c_str());
            builder->target->emitTraceMessage(builder, msgStr.c_str());

            builder->emitIndent();
            builder->appendFormat("if ((u8*)%s < %s + BYTES(%d)) ", program->packetEndVar.c_str(),
                                  program->headerStartVar.c_str(), width);
            builder->blockStart();
            builder->target->emitTraceMessage(builder,
                                              "Deparser: invalid packet (packet too short)");
            builder->emitIndent();
            // We immediately return instead of jumping to reject state.
            // It avoids reaching BPF_COMPLEXITY_LIMIT_JMP_SEQ.
            builder->appendFormat("return %s;", builder->target->abortReturnCode().c_str());
            builder->newline();
            builder->blockEnd(true);
            builder->emitIndent();
            builder->newline();
            unsigned hdrOffsetBits = 0;
            for (auto f : headerToEmit->fields) {
                auto ftype = deparser->program->typeMap->getType(f);
                auto etype = EBPFTypeFactory::instance->create(ftype);
                auto et = etype->to<IHasWidth>();
                if (et == nullptr) {
                    ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                                "Only headers with fixed widths supported %1%", f);
                    return;
                }
                emitField(builder, f->name, expr, hdrOffsetBits, etype);
                hdrOffsetBits += et->widthInBits();
            }

            // Increment header pointer
            builder->emitIndent();
            builder->appendFormat("%s += BYTES(%u);", program->headerStartVar.c_str(), width);
            builder->newline();

            builder->blockEnd(true);
        } else {
            BUG("emit() should only be invoked for packet_out");
        }
    }
}

void DeparserHdrEmitTranslator::emitField(CodeBuilder *builder, cstring field,
                                          const IR::Expression *hdrExpr, unsigned hdrOffsetBits,
                                          EBPF::EBPFType *type) {
    unsigned alignment = hdrOffsetBits % 8;
    auto program = deparser->program;

    auto et = type->to<IHasWidth>();
    if (et == nullptr) {
        ::P4::error(ErrorType::ERR_UNSUPPORTED_ON_TARGET,
                    "Only headers with fixed widths supported %1%", hdrExpr);
        return;
    }
    unsigned widthToEmit = et->widthInBits();
    unsigned emitSize = 0;
    cstring swap = cstring::empty, msgStr;

    if (widthToEmit <= 64) {
        if (program->options.emitTraceMessages) {
            builder->emitIndent();
            builder->blockStart();
            builder->emitIndent();
            builder->append("u64 tmp = ");
            visit(hdrExpr);
            builder->appendFormat(".%s", field.c_str());
            builder->endOfStatement(true);
            msgStr = absl::StrFormat("Deparser: emitting field %v=0x%%llx (%u bits)", field,
                                     widthToEmit);
            builder->target->emitTraceMessage(builder, msgStr.c_str(), 1, "tmp");
            builder->blockEnd(true);
        }
    } else {
        msgStr = absl::StrFormat("Deparser: emitting field %v (%u bits)", field, widthToEmit);
        builder->target->emitTraceMessage(builder, msgStr.c_str());
    }

    if (widthToEmit <= 8) {
        emitSize = 8;
    } else if (widthToEmit <= 16) {
        swap = "bpf_htons"_cs;
        emitSize = 16;
    } else if (widthToEmit <= 32) {
        swap = "htonl"_cs;
        emitSize = 32;
    } else if (widthToEmit <= 64) {
        swap = "htonll"_cs;
        emitSize = 64;
    }
    unsigned shift =
        widthToEmit < 8 ? (emitSize - alignment - widthToEmit) : (emitSize - widthToEmit);

    if (!swap.isNullOrEmpty()) {
        builder->emitIndent();
        visit(hdrExpr);
        builder->appendFormat(".%v = %v(", field, swap);
        visit(hdrExpr);
        builder->appendFormat(".%v", field);
        if (shift != 0) builder->appendFormat(" << %d", shift);
        builder->append(")");
        builder->endOfStatement(true);
    }
    // Byte i of the field goes to the last bits of output byte i, and what does not fit goes to
    // the first bits of output byte i + 1. The field bits sit at the top of each byte, except in
    // a field narrower than 8 bits, whose only byte holds the value at the bottom.
    unsigned topBit = widthToEmit < 8 ? widthToEmit : 8;
    unsigned freeBits = 8 - alignment;
    unsigned left = widthToEmit;
    for (unsigned i = 0; i < (widthToEmit + 7) / 8; i++) {
        builder->emitIndent();
        builder->appendFormat("%s = ((char*)(&", program->byteVar.c_str());
        visit(hdrExpr);
        builder->appendFormat(".%v))[%d]", field, i);
        builder->endOfStatement(true);
        unsigned bitsInByte = std::min(left, topBit);
        unsigned bitsHere = std::min(bitsInByte, freeBits);
        unsigned bitsInNext = bitsInByte - bitsHere;
        BUG_CHECK((bitsHere > 0) && (bitsHere <= 8), "invalid bitsHere %d", bitsHere);
        builder->emitIndent();
        if (bitsHere == 8) {  // write whole byte
            builder->appendFormat("write_byte(%s, BYTES(%u) + %d, (%s))",
                                  program->headerStartVar.c_str(), hdrOffsetBits,
                                  i,  // do not reverse byte order
                                  program->byteVar.c_str());
        } else {  // write partial
            builder->appendFormat("write_partial_ex(%s + BYTES(%u) + %d, %d, %d, (%s >> %d))",
                                  program->headerStartVar.c_str(), hdrOffsetBits,
                                  i,  // do not reverse byte order
                                  bitsHere, freeBits - bitsHere, program->byteVar.c_str(),
                                  topBit - bitsHere);
        }
        builder->endOfStatement(true);
        if (bitsInNext > 0) {
            builder->emitIndent();
            builder->appendFormat("write_partial_ex(%s + BYTES(%u) + %d + 1, %d, %d, (%s",
                                  program->headerStartVar.c_str(), hdrOffsetBits,
                                  i,  // do not reverse byte order
                                  bitsInNext, 8 - bitsInNext, program->byteVar.c_str());
            unsigned nextShift = topBit - bitsHere - bitsInNext;
            if (nextShift != 0) builder->appendFormat(" >> %d", nextShift);
            builder->append("))");
            builder->endOfStatement(true);
        }
        left -= bitsInByte;
    }
    builder->newline();
}

bool EBPFDeparser::build() {
    hitVariable = program->refMap->newName("hit");
    auto pl = controlBlock->container->type->applyParams;
    if (pl->size() != 2) {
        ::P4::error(ErrorType::ERR_EXPECTED,
                    "Expected deparser block to have exactly 2 parameters");
        return false;
    }

    auto it = pl->parameters.begin();
    headers = *it;
    ++it;
    packet_out = *it;

    codeGen = new EBPF::ControlBodyTranslator(this);
    codeGen->substitute(headers, parserHeaders);

    scanConstants();
    return ::P4::errorCount() == 0;
}

void EBPFDeparser::emitBufferAdjusts(CodeBuilder *builder) const {
    builder->newline();
    builder->emitIndent();

    builder->appendFormat("long %s = BYTES(%s) - (%s - (u8*)%s)", outerHdrOffsetVar.c_str(),
                          outerHdrLengthVar.c_str(), program->headerStartVar.c_str(),
                          program->packetStartVar.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("if (%s != 0) ", outerHdrOffsetVar.c_str());
    builder->blockStart();
    builder->target->emitTraceMessage(builder, "Deparser: pkt_len adjusting by %d B", 1,
                                      outerHdrOffsetVar.c_str());
    builder->emitIndent();
    builder->appendFormat("int %s = 0", returnCode.c_str());
    builder->endOfStatement(true);
    builder->emitIndent();
    builder->appendFormat("%s = ", returnCode.c_str());
    program->progTarget->emitResizeBuffer(builder, program->model.CPacketName.toString(),
                                          outerHdrOffsetVar);
    builder->endOfStatement(true);

    builder->emitIndent();
    builder->appendFormat("if (%s) ", returnCode.c_str());
    builder->blockStart();
    builder->target->emitTraceMessage(builder, "Deparser: pkt_len adjust failed");
    builder->emitIndent();
    // We immediately return instead of jumping to reject state.
    // It avoids reaching BPF_COMPLEXITY_LIMIT_JMP_SEQ.
    builder->appendFormat("return %s;", builder->target->abortReturnCode().c_str());
    builder->newline();
    builder->blockEnd(true);
    builder->target->emitTraceMessage(builder, "Deparser: pkt_len adjusted");
    builder->blockEnd(true);
}

void EBPFDeparser::emit(CodeBuilder *builder) {
    codeGen->setBuilder(builder);

    for (auto a : controlBlock->container->controlLocals) emitDeclaration(builder, a);

    emitDeparserExternCalls(builder);
    builder->newline();

    emitPreDeparser(builder);

    builder->emitIndent();
    builder->appendFormat("int %s = 0", this->outerHdrLengthVar.c_str());
    builder->endOfStatement(true);

    auto prepareBufferTranslator = new DeparserPrepareBufferTranslator(this);
    prepareBufferTranslator->setBuilder(builder);
    prepareBufferTranslator->copyPointerVariables(codeGen);
    prepareBufferTranslator->copySubstitutions(codeGen);
    controlBlock->container->body->apply(*prepareBufferTranslator);

    emitBufferAdjusts(builder);

    builder->emitIndent();
    builder->appendFormat("%v = %v;", program->packetStartVar,
                          builder->target->dataOffset(program->model.CPacketName.toString()));
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%v = %v;", program->headerStartVar, program->packetStartVar);
    builder->newline();
    builder->emitIndent();
    builder->appendFormat("%v = %v;", program->packetEndVar,
                          builder->target->dataEnd(program->model.CPacketName.toString()));
    builder->newline();

    // emit headers
    auto hdrEmitTranslator = new DeparserHdrEmitTranslator(this);
    hdrEmitTranslator->setBuilder(builder);
    hdrEmitTranslator->copyPointerVariables(codeGen);
    hdrEmitTranslator->copySubstitutions(codeGen);
    controlBlock->container->body->apply(*hdrEmitTranslator);

    builder->newline();
}

}  // namespace P4::EBPF
