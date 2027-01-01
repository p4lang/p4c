/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

header pair_t {
    bit<8> a;
    bit<8> b;
}

struct headers_t {
    ethernet_t eth;
    pair_t pair;
}

struct metadata_t {}

parser p(packet_in pkt, out headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    state start {
        pkt.extract(h.eth);
        pkt.extract(h.pair);
        transition accept;
    }
}

control vrfy(inout headers_t h, inout metadata_t m) { apply {} }

control ingress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
        // Each initializer reads the header that it is assigned to, so the midend goes
        // through a temporary, which must be valid like the header it initializes.
        h.eth = { h.eth.src, h.eth.dst, h.eth.etherType };
        h = { h.eth, { h.pair.b, h.pair.a } };
        sm.egress_spec = 1;
    }
}

control egress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) { apply {} }

control update(inout headers_t h, inout metadata_t m) { apply {} }

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit(h.eth);
        pkt.emit(h.pair);
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
