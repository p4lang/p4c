// SPDX-FileCopyrightText: 2022 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/testgen/targets/ebpf/expr_stepper.h"

#include <functional>
#include <vector>

#include <boost/multiprecision/cpp_int.hpp>

#include "backends/p4tools/common/lib/taint.h"
#include "backends/p4tools/common/lib/trace_event_types.h"
#include "backends/p4tools/common/lib/variables.h"
#include "ir/irutils.h"
#include "ir/solver.h"
#include "lib/cstring.h"
#include "lib/error.h"

#include "backends/p4tools/modules/testgen/core/program_info.h"
#include "backends/p4tools/modules/testgen/core/small_step/expr_stepper.h"
#include "backends/p4tools/modules/testgen/lib/continuation.h"
#include "backends/p4tools/modules/testgen/lib/exceptions.h"
#include "backends/p4tools/modules/testgen/lib/execution_state.h"
#include "backends/p4tools/modules/testgen/targets/ebpf/table_stepper.h"
#include "backends/p4tools/modules/testgen/targets/ebpf/test_spec.h"

namespace P4::P4Tools::P4Testgen::EBPF {

/// The states of a connection in the tcp_conntrack extern. The values match extern-conntrack.c.
enum ConntrackState { SYNSENT = 1, SYNACKED, ESTABLISHED };

/// @returns the value of the field @param fieldName of the header @param headerName. Throws if
/// @param headers does not have such a field, or if the type of the field is not bit<width>.
static const IR::Expression *getConntrackField(const IR::StructExpression *headers,
                                               cstring headerName, cstring fieldName, int width) {
    const auto *headerRef = headers->getField(headerName);
    const auto *header =
        headerRef != nullptr ? headerRef->expression->to<IR::HeaderExpression>() : nullptr;
    const auto *field = header != nullptr ? header->getField(fieldName) : nullptr;
    const auto *type = field != nullptr ? field->expression->type->to<IR::Type_Bits>() : nullptr;
    if (type == nullptr || type->isSigned || type->width_bits() != width) {
        TESTGEN_UNIMPLEMENTED("tcp_conntrack requires the header field %1%.%2% of type bit<%3%>.",
                              headerName, fieldName, width);
    }
    return field->expression;
}

EBPFExprStepper::EBPFExprStepper(ExecutionState &state, AbstractSolver &solver,
                                 const ProgramInfo &programInfo)
    : ExprStepper(state, solver, programInfo) {}

const EBPFExprStepper::ExternMethodImpls<EBPFExprStepper> EBPFExprStepper::EBPF_EXTERN_METHOD_IMPLS(
    {
        /* ======================================================================================
         *  CounterArray.add
         *  A counter array is a dense or sparse array of unsigned 32-bit values, visible to the
         *  control-plane as an EBPF map (array or hash).
         *  Each counter is addressed by a 32-bit index.
         *  Counters can only be incremented by the data-plane, but they can be read or
         *  reset by the control-plane.
         *
         *  CounterArray.add: Add value to counter with specified index.
         * ====================================================================================== */
        // TODO: Count currently has no effect in the symbolic interpreter.
        {"CounterArray.add"_cs,
         {"index"_cs, "value"_cs},
         [](const ExternInfo & /*externInfo*/, EBPFExprStepper &stepper) {
             warning("CounterArray.add not fully implemented.");
             auto &nextState = stepper.state.clone();
             nextState.popBody();
             stepper.result->emplace_back(nextState);
         }},
        /* ======================================================================================
         *  CounterArray.increment
         *  A counter array is a dense or sparse array of unsigned 32-bit values, visible to the
         *  control-plane as an EBPF map (array or hash).
         *  Each counter is addressed by a 32-bit index.
         *  Counters can only be incremented by the data-plane, but they can be read or
         *  reset by the control-plane.
         *
         *  CounterArray.increment: Add value to counter with specified index.
         * ====================================================================================== */
        // TODO: Count currently has no effect in the symbolic interpreter.
        {"CounterArray.increment"_cs,
         {"index"_cs},
         [](const ExternInfo & /*externInfo*/, EBPFExprStepper &stepper) {
             warning("CounterArray.increment not fully implemented.");
             auto &nextState = stepper.state.clone();
             nextState.popBody();
             stepper.result->emplace_back(nextState);
         }},
        /* ======================================================================================
         *  verify_ipv4_checksum
         *  This is a user-defined function.
         *  This function implements method to verify IP checksum.
         *  @param iphdr Structure representing IP header. The IP header is generated by the P4
         *  compiler and defined in test.h.
         *  @return True if checksum is correct.
         * Implemented in testdata/ebpf/classic/extern-checksum.c
         * ====================================================================================== */
        {"*method.verify_ipv4_checksum"_cs,
         {"iphdr"_cs},
         [](const ExternInfo &externInfo, EBPFExprStepper &stepper) {
             const auto *ipHdrRef = externInfo.externArguments.at(0)->expression;
             if (!(ipHdrRef->is<IR::Member>() || ipHdrRef->is<IR::PathExpression>())) {
                 TESTGEN_UNIMPLEMENTED("IP header input %1% of type %2% not supported", ipHdrRef,
                                       ipHdrRef->type);
             }
             // Input must be an IPv4 header.
             ipHdrRef->type->checkedTo<IR::Type_Header>();

             const auto &validVar = stepper.state.get(ToolsVariables::getHeaderValidity(ipHdrRef));
             // Check whether the validity bit of the header is false.
             // If yes, do not bother evaluating the checksum.
             auto emitIsTainted = Taint::hasTaint(validVar);
             if (emitIsTainted || !validVar->checkedTo<IR::BoolLiteral>()->value) {
                 auto &nextState = stepper.state.clone();
                 nextState.replaceTopBody(Continuation::Return(IR::BoolLiteral::get(false)));
                 stepper.result->emplace_back(nextState);
                 return;
             }
             // Define a series of short-hand variables. These are hardcoded just like the extern.
             const auto *version = stepper.state.get(new IR::Member(ipHdrRef, "version"));
             const auto *ihl = stepper.state.get(new IR::Member(ipHdrRef, "ihl"));
             const auto *diffserv = stepper.state.get(new IR::Member(ipHdrRef, "diffserv"));
             const auto *totalLen = stepper.state.get(new IR::Member(ipHdrRef, "totalLen"));
             const auto *identification =
                 stepper.state.get(new IR::Member(ipHdrRef, "identification"));
             const auto *flags = stepper.state.get(new IR::Member(ipHdrRef, "flags"));
             const auto *fragOffset = stepper.state.get(new IR::Member(ipHdrRef, "fragOffset"));
             const auto *ttl = stepper.state.get(new IR::Member(ipHdrRef, "ttl"));
             const auto *protocol = stepper.state.get(new IR::Member(ipHdrRef, "protocol"));
             const auto *hdrChecksum = stepper.state.get(new IR::Member(ipHdrRef, "hdrChecksum"));
             const auto *srcAddr = stepper.state.get(new IR::Member(ipHdrRef, "srcAddr"));
             const auto *dstAddr = stepper.state.get(new IR::Member(ipHdrRef, "dstAddr"));
             const auto *bt8 = IR::Type_Bits::get(8);
             const auto *bt16 = IR::Type_Bits::get(16);
             const auto *bt32 = IR::Type_Bits::get(32);

             // The checksum is computed as a series of 16-bit additions.
             // We need to widen to 32 bits to handle overflows.
             // These overflows are added to the checksum at the end.
             const IR::Expression *checksum = new IR::Cast(
                 bt32, new IR::Concat(bt16, new IR::Concat(bt8, version, ihl), diffserv));
             checksum = new IR::Add(bt32, checksum, new IR::Cast(bt32, totalLen));
             checksum = new IR::Add(bt32, checksum, new IR::Cast(bt32, identification));
             checksum = new IR::Add(bt32, checksum,
                                    new IR::Cast(bt32, new IR::Concat(bt16, flags, fragOffset)));
             checksum = new IR::Add(bt32, checksum,
                                    new IR::Cast(bt32, new IR::Concat(bt16, ttl, protocol)));
             checksum = new IR::Add(bt32, checksum, new IR::Cast(bt32, hdrChecksum));
             checksum =
                 new IR::Add(bt32, checksum, new IR::Cast(bt32, new IR::Slice(srcAddr, 31, 16)));
             checksum =
                 new IR::Add(bt32, checksum, new IR::Cast(bt32, new IR::Slice(srcAddr, 15, 0)));
             checksum =
                 new IR::Add(bt32, checksum, new IR::Cast(bt32, new IR::Slice(dstAddr, 31, 16)));
             checksum =
                 new IR::Add(bt32, checksum, new IR::Cast(bt32, new IR::Slice(dstAddr, 15, 0)));
             checksum =
                 new IR::Add(bt16, new IR::Slice(checksum, 31, 16), new IR::Slice(checksum, 15, 0));
             const auto *calcResult = new IR::Cmpl(bt16, checksum);
             const auto *comparison = new IR::Equ(calcResult, IR::Constant::get(bt16, 0));
             auto &nextState = stepper.state.clone();
             nextState.replaceTopBody(Continuation::Return(comparison));
             stepper.result->emplace_back(nextState);
         }},
        /* ======================================================================================
         *  tcp_conntrack
         *  This file implements sample C extern function. It contains definition of the following C
         *  extern function:
         *  bool tcp_conntrack(in Headers_t hdrs)
         *  The implementation shows how to use BPF maps in the C extern function to perform
         * stateful packet processing.
         * Implemented in testdata/ebpf/classic/extern-conntrack.c
         * ====================================================================================== */
        {"*method.tcp_conntrack"_cs,
         {"hdrs"_cs},
         [](const ExternInfo &externInfo, EBPFExprStepper &stepper) {
             const auto *headers =
                 externInfo.externArguments.at(0)->expression->to<IR::StructExpression>();
             if (headers == nullptr || !externInfo.originalCall.type->is<IR::Type_Boolean>()) {
                 TESTGEN_UNIMPLEMENTED(
                     "tcp_conntrack must take a struct of headers and return a bool.");
             }
             const auto *syn = getConntrackField(headers, "tcp"_cs, "syn"_cs, 1);
             const auto *ack = getConntrackField(headers, "tcp"_cs, "ack"_cs, 1);
             const auto *srcPort = getConntrackField(headers, "tcp"_cs, "srcPort"_cs, 16);
             const auto *dstPort = getConntrackField(headers, "tcp"_cs, "dstPort"_cs, 16);
             const auto *srcAddr = getConntrackField(headers, "ipv4"_cs, "srcAddr"_cs, 32);
             const auto *dstAddr = getConntrackField(headers, "ipv4"_cs, "dstAddr"_cs, 32);
             for (const auto *expr : {srcPort, dstPort, srcAddr, dstAddr}) {
                 if (Taint::hasTaint(expr)) {
                     TESTGEN_UNIMPLEMENTED("tcp_conntrack with an unpredictable connection.");
                 }
             }

             // We do not model how a call changes the map, so a later call would see a stale entry.
             if (stepper.state.hasProperty("tcp_conntrack_called"_cs)) {
                 TESTGEN_UNIMPLEMENTED("Multiple calls to tcp_conntrack on the same path.");
             }

             const auto flagsAre = [&](int synValue, int ackValue) {
                 return new IR::LAnd(new IR::Equ(syn, IR::Constant::get(syn->type, synValue)),
                                     new IR::Equ(ack, IR::Constant::get(ack->type, ackValue)));
             };
             const auto *isSyn = flagsAre(1, 0);
             const auto *isSynAck = flagsAre(1, 1);
             const auto *isAck = flagsAre(0, 1);
             const auto *notSyn = new IR::LNot(IR::Type::Boolean::get(), isSyn);
             const auto *always = IR::BoolLiteral::get(true);
             const auto *accept = IR::BoolLiteral::get(true);
             const auto *reject = IR::BoolLiteral::get(false);

             // Choose the map entry which exists before the packet arrives. The test back end
             // passes it to the extern. The flags decide whether the extern accepts the packet,
             // which the caller can branch on.
             const auto addCase = [&](cstring description, const ExternInit *entry,
                                      const IR::Expression *cond, const IR::Expression *result) {
                 auto &nextState = stepper.state.clone();
                 nextState.setProperty("tcp_conntrack_called"_cs, true);
                 nextState.add(
                     *new TraceEvents::GenericDescription("Conntrack entry"_cs, description));
                 if (entry != nullptr) {
                     nextState.addTestObject("extern_inits"_cs, "tcp_conntrack"_cs, entry);
                 }
                 nextState.replaceTopBody(Continuation::Return(result));
                 stepper.result->emplace_back(cond, stepper.state, nextState);
             };
             const auto makeEntry = [&](ConntrackState state, const IR::Expression *server) {
                 return new ExternInit(
                     {{"srcAddr"_cs, srcAddr},
                      {"dstAddr"_cs, dstAddr},
                      {"srcPort"_cs, srcPort},
                      {"dstPort"_cs, dstPort},
                      {"state"_cs, IR::Constant::get(IR::Type_Bits::get(8), state)},
                      {"server"_cs, server}});
             };

             // There is no entry. Only a SYN can open a connection.
             addCase("none"_cs, nullptr, always, isSyn);

             // The server sends the packet.
             addCase("SYNSENT, sender is server"_cs, makeEntry(SYNSENT, srcAddr), always, isSynAck);
             addCase("SYNACKED, sender is server"_cs, makeEntry(SYNACKED, srcAddr), always, reject);
             addCase("ESTABLISHED, sender is server"_cs, makeEntry(ESTABLISHED, srcAddr), always,
                     accept);

             // The client sends the packet. The extern identifies the server by its address. If
             // both addresses are the same, the sender always counts as the server.
             const auto *isClient = new IR::Neq(srcAddr, dstAddr);
             addCase("SYNSENT, sender is client"_cs, makeEntry(SYNSENT, dstAddr), isClient, reject);
             addCase("SYNACKED, sender is client"_cs, makeEntry(SYNACKED, dstAddr), isClient,
                     isAck);
             addCase("ESTABLISHED, sender is client"_cs, makeEntry(ESTABLISHED, dstAddr), isClient,
                     notSyn);
         }},
    });

void EBPFExprStepper::evalExternMethodCall(const ExternInfo &externInfo) {
    auto method = EBPF_EXTERN_METHOD_IMPLS.find(externInfo.externObjectRef, externInfo.methodName,
                                                externInfo.externArguments);
    if (method.has_value()) {
        return method.value()(externInfo, *this);
    }
    // Lastly, check whether we are calling an internal extern method.
    return ExprStepper::evalExternMethodCall(externInfo);
}  // NOLINT

bool EBPFExprStepper::preorder(const IR::P4Table *table) {
    // Delegate to the tableStepper.
    EBPFTableStepper tableStepper(this, table);

    return tableStepper.eval();
}

}  // namespace P4::P4Tools::P4Testgen::EBPF
