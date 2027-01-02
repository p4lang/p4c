/*
 * SPDX-FileCopyrightText: 2026 Prashant Sengar
 * Copyright 2026 Prashant Sengar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ebpf_model.p4>

// The packet carries a 128-bit value followed by its expected low-order bits, and a signed value
// with the same low byte.
header Key_t {
    bit<128> value;
    bit<64>  low64;
    bit<32>  low32;
    bit<8>   low8;
    bit<3>   pad;
    bit<1>   low1;
    bit<20>  low20;
    int<128> svalue;
}

struct Headers_t {
    Key_t key;
}

parser ParserImpl(packet_in p, out Headers_t hdr) {
    state start {
        p.extract(hdr.key);
        transition select(hdr.key.value) {
            128w0xabcd0000000000000000000000000000 &&&
            128w0xffff0000000000000000000000000000: accept;
            default: reject;
        }
    }
}

control Filter(inout Headers_t hdr, out bool pass) {
    apply {
        bit<128> copy = hdr.key.value;
        pass = hdr.key.value[63:0] == hdr.key.low64 &&
               hdr.key.value[31:0] == hdr.key.low32 &&
               (bit<8>)copy == hdr.key.low8 &&
               hdr.key.value[0:0] == hdr.key.low1 &&
               hdr.key.value[19:0] == hdr.key.low20 &&
               hdr.key.svalue[7:0] == hdr.key.low8 &&
               (bit<0>)copy == 0;
    }
}

ebpfFilter(ParserImpl(), Filter()) main;
