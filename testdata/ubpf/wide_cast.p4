/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ubpf_model.p4>

// The packet carries a 128-bit value followed by its expected low-order bits. uBPF stores the
// value with its least significant byte first.
header Wide_t {
    bit<128> value;
    bit<64>  low64;
    bit<32>  low32;
    bit<8>   low8;
    bit<3>   pad;
    bit<1>   low1;
    bit<20>  low20;
}

struct Headers_t {
    Wide_t wide;
}

struct metadata {}

parser prs(packet_in p, out Headers_t hdr, inout metadata meta,
           inout standard_metadata std_meta) {
    state start {
        p.extract(hdr.wide);
        transition accept;
    }
}

control pipe(inout Headers_t hdr, inout metadata meta, inout standard_metadata std_meta) {
    apply {
        bit<128> copy = hdr.wide.value;
        bool match = hdr.wide.value[63:0] == hdr.wide.low64 &&
                     hdr.wide.value[31:0] == hdr.wide.low32 &&
                     (bit<8>)copy == hdr.wide.low8 &&
                     hdr.wide.value[0:0] == hdr.wide.low1 &&
                     hdr.wide.value[19:0] == hdr.wide.low20;
        if (!match) {
            mark_to_drop();
        }
    }
}

control dprs(packet_out packet, in Headers_t hdr) {
    apply {
        packet.emit(hdr.wide);
    }
}

ubpf(prs(), pipe(), dprs()) main;
