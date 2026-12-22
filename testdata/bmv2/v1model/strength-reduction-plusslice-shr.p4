/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header H {
    bit<32> data;
    bit<4>  idx;
    bit<7>  sh;
    bit<5>  pad;
    bit<16> out1;
    bit<16> out2;
    bit<16> out3;
    bit<8>  value;
    bit<8>  offset;
    bit<8>  result;
}

struct Headers {
    H h;
}

struct Meta {}

parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        packet.extract(h.h);
        transition accept;
    }
}

control Verify(inout Headers h, inout Meta m) { apply {} }

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        h.h.out1 = (h.h.data >> h.h.sh)[h.h.idx +: 16];
        h.h.out2 = (h.h.data >> 7w0)[h.h.idx +: 16];
        h.h.out3 = (h.h.data >> 7w10)[h.h.sh +: 16];
        // On BMv2, 8-bit offset must not widen to a 9-bit shift amount.
        h.h.result = (bit<8>) ((h.h.value >> 8w1)[h.h.offset +: 4]);
        sm.egress_spec = 0;
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
control Update(inout Headers h, inout Meta m) { apply {} }

control D(packet_out packet, in Headers h) {
    apply {
        packet.emit(h.h);
    }
}

V1Switch(P(), Verify(), I(), E(), Update(), D()) main;
