/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ebpf_model.p4>

header H {
    bit<32> x;
}

struct Headers_t {
    H h;
}

extern void f(in bit<32> a, @optional in bit<32> b, in bit<32> c);

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    apply {
        f(a = 1, c = 3);
        f(c = 3, a = 1);
        pass = true;
    }
}

ebpfFilter(prs(), pipe()) main;
