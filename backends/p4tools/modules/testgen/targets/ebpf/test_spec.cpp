// SPDX-FileCopyrightText: 2022 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include "backends/p4tools/modules/testgen/targets/ebpf/test_spec.h"

namespace P4::P4Tools::P4Testgen::EBPF {

using namespace P4::literals;

ConntrackEntry::ConntrackEntry(State state, const IR::Expression *server,
                               const IR::Expression *srcAddr, const IR::Expression *dstAddr,
                               const IR::Expression *srcPort, const IR::Expression *dstPort)
    : state(state),
      server(server),
      srcAddr(srcAddr),
      dstAddr(dstAddr),
      srcPort(srcPort),
      dstPort(dstPort) {}

ConntrackEntry::State ConntrackEntry::getState() const { return state; }
const IR::Expression *ConntrackEntry::getServer() const { return server; }
const IR::Expression *ConntrackEntry::getSrcAddr() const { return srcAddr; }
const IR::Expression *ConntrackEntry::getDstAddr() const { return dstAddr; }
const IR::Expression *ConntrackEntry::getSrcPort() const { return srcPort; }
const IR::Expression *ConntrackEntry::getDstPort() const { return dstPort; }

cstring ConntrackEntry::getObjectName() const { return "ConntrackEntry"_cs; }

const ConntrackEntry *ConntrackEntry::evaluate(const Model &model, bool doComplete) const {
    return new ConntrackEntry(
        state, model.evaluate(server, doComplete), model.evaluate(srcAddr, doComplete),
        model.evaluate(dstAddr, doComplete), model.evaluate(srcPort, doComplete),
        model.evaluate(dstPort, doComplete));
}

}  // namespace P4::P4Tools::P4Testgen::EBPF
