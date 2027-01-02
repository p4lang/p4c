/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ebpf_model.p4>

// Casts and slices of a 128-bit value are only supported if they keep at most its low 64 bits and
// the result is unsigned.
header Wide_t {
    bit<128> value;
    bit<96>  low96;
    bit<32>  mid32;
    int<128> svalue;
    int<24>  s24;
    int<8>   s8;
}

struct Headers_t {
    Wide_t wide;
}

parser ParserImpl(packet_in p, out Headers_t hdr) {
    state start {
        p.extract(hdr.wide);
        transition accept;
    }
}

control Filter(inout Headers_t hdr, out bool pass) {
    apply {
        hdr.wide.low96 = (bit<96>)hdr.wide.value;
        hdr.wide.mid32 = hdr.wide.value[39:8];
        hdr.wide.s24 = (int<24>)(int<20>)hdr.wide.svalue;
        hdr.wide.s8 = (int<8>)hdr.wide.svalue;
        pass = true;
    }
}

ebpfFilter(ParserImpl(), Filter()) main;
