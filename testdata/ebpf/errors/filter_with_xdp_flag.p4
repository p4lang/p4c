// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

// Compiled with --xdp --arch=filter. --xdp only applies to PSA and an ebpfFilter program runs on
// TC, so the compiler must reject it instead of emitting a TC program with XDP return codes.

#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct Headers {
    Ethernet ethernet;
}

parser prs(packet_in p, out Headers headers) {
    state start {
        p.extract(headers.ethernet);
        transition accept;
    }
}

control pipe(inout Headers headers, out bool pass) {
    apply {
        pass = true;
    }
}

ebpfFilter(prs(), pipe()) main;
