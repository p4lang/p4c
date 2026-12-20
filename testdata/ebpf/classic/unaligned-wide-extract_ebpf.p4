// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

header H {
    bit<1> flag;
    bit<64> value;
    bit<7> padding;
    bit<8> trailer;
}
struct Headers {
    Ethernet ethernet;
    H h;
}

parser Parse(packet_in p, out Headers h) {
    state start {
        p.extract(h.ethernet);
        p.extract(h.h);
        transition accept;
    }
}

control Filter(inout Headers h, out bool pass) {
    apply { pass = h.h.value == 64w0x8000000000000001; }
}

ebpfFilter(Parse(), Filter()) main;
