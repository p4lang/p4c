/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

struct pair_t {
    @deprecated("Please use 'second' instead.")
    bit<8> first;
    bit<8> second;
}

header hdr_t { bit<8> f; }

struct stack_t {
    @deprecated("Please use 'newer' instead.")
    hdr_t[2] old;
    hdr_t[2] newer;
}

control C(inout stack_t s);
control cc(inout stack_t s) {
    pair_t p;
    apply {
        p = { first = 0, second = 0 };
        p.second = p.first;
        s.old[0].f = 1;
    }
}
parser P(packet_in pkt, out stack_t s);
package top(P p, C c);
parser parse(packet_in pkt, out stack_t s) {
    state start {
        pkt.extract(s.old.next);
        transition accept;
    }
}
top(parse(), cc()) main;
