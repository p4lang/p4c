// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

parser pars<H>(packet_in p, out H h);
package topP<H>(pars<H> p);

header header1 {
    bit<32> f1;
    int<16> i1;
}

struct headers {
    header1 hdr1;
}

parser Parser(packet_in packet, out headers hdr) {
    state start {
        packet.extract(hdr.hdr1);
        hdr.hdr1.i1 = (int)(bit<16>)hdr.hdr1.f1;
        transition accept;
    }
}

topP(Parser()) main;
