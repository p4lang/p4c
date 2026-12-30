/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header op_t {
    bit<8> value;
    bit<8> offset;
    bit<4> slice;
    bit<4> shifted_slice;
    bit<4> int_slice;
    bit<4> pad;
    bit<16> wide;
    bit<8> wide_slice;
    bit<8> full_slice;
}

struct headers_t {
    op_t op;
}

struct metadata_t {}

parser p(packet_in pkt, out headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    state start {
        pkt.extract(h.op);
        transition accept;
    }
}

control vrfy(inout headers_t h, inout metadata_t m) { apply {} }

control ingress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
        h.op.slice = h.op.value[h.op.offset +: 4];
        h.op.shifted_slice = (h.op.value << 4)[h.op.offset +: 4];
        h.op.int_slice = ((int<8>)h.op.value)[h.op.offset +: 4];
        h.op.wide_slice = h.op.wide[h.op.offset +: 8];  // A value wider than its offset.
        h.op.full_slice = h.op.value[h.op.offset +: 8];  // A slice as wide as its value.
        // Fix the values and give each offset its own port, so P4Testgen makes one test per offset.
        if (h.op.value != 0xD6 || h.op.wide != 0xD6A5) {
            mark_to_drop(sm);
        } else if (h.op.offset == 0) {
            sm.egress_spec = 0;
        } else if (h.op.offset == 3) {
            sm.egress_spec = 1;
        } else if (h.op.offset == 4) {  // The last full slice.
            sm.egress_spec = 2;
        } else if (h.op.offset == 5) {  // Crosses the top bit.
            sm.egress_spec = 3;
        } else if (h.op.offset == 255) {
            sm.egress_spec = 4;
        } else {
            mark_to_drop(sm);
        }
    }
}

control egress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) { apply {} }

control update(inout headers_t h, inout metadata_t m) { apply {} }

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit(h.op);
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
