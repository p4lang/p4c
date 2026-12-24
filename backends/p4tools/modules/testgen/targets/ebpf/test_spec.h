/*
 * SPDX-FileCopyrightText: 2022 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_
#define BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_

#include "backends/p4tools/modules/testgen/lib/test_object.h"

namespace P4::P4Tools::P4Testgen::EBPF {

/// An entry that must be in the map of the tcp_conntrack extern before the test packet is sent.
/// See testdata/ebpf/classic/extern-conntrack.c.
class ConntrackEntry : public TestObject {
 public:
    /// The connection states. The values match the enum in extern-conntrack.c.
    enum State { SYNSENT = 1, SYNACKED, ESTABLISHED };

 private:
    State state;

    /// The IP address of the server.
    const IR::Expression *server;

    /// The addresses and ports of the packet. Together they identify the connection.
    const IR::Expression *srcAddr;
    const IR::Expression *dstAddr;
    const IR::Expression *srcPort;
    const IR::Expression *dstPort;

 public:
    ConntrackEntry(State state, const IR::Expression *server, const IR::Expression *srcAddr,
                   const IR::Expression *dstAddr, const IR::Expression *srcPort,
                   const IR::Expression *dstPort);

    [[nodiscard]] State getState() const;
    [[nodiscard]] const IR::Expression *getServer() const;
    [[nodiscard]] const IR::Expression *getSrcAddr() const;
    [[nodiscard]] const IR::Expression *getDstAddr() const;
    [[nodiscard]] const IR::Expression *getSrcPort() const;
    [[nodiscard]] const IR::Expression *getDstPort() const;
    [[nodiscard]] cstring getObjectName() const override;
    [[nodiscard]] const ConntrackEntry *evaluate(const Model &model,
                                                 bool doComplete) const override;

    DECLARE_TYPEINFO(ConntrackEntry, TestObject);
};

}  // namespace P4::P4Tools::P4Testgen::EBPF

#endif /* BACKENDS_P4TOOLS_MODULES_TESTGEN_TARGETS_EBPF_TEST_SPEC_H_ */
