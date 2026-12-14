/*
 * SPDX-FileCopyrightText: 2026 Harshit Gupta
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

parser First<T, U>(in T x, in U y, inout bit<9> outA, inout bit<8> outB);
parser Second<T, U>(in T x, in U y, inout bit<9> outA, inout bit<8> outB);

parser FirstImpl<T, U>(in T x, in U y, inout bit<9> outA, inout bit<8> outB)
    (Second<U, T> other) {
    state start {
        other.apply(y, x, outA, outB);
        transition accept;
    }
}

parser SecondImpl<T, U>(in T x, in U y, inout bit<9> outA, inout bit<8> outB)
    (First<U, T> other) {
    state start {
        other.apply(y, x, outA, outB);
        transition accept;
    }
}

parser End(in bit<9> x, in bit<8> y, inout bit<9> outA, inout bit<8> outB) {
    state start {
        outA = x;
        outB = y;
        transition accept;
    }
}

parser RedundantGeneric<T>(in T x) {
    state start {
        transition accept;
    }
}

struct Headers {}
struct Meta { bit<9> a; bit<8> b; }

parser P(packet_in pkt, out Headers hdr, inout Meta meta,
         inout standard_metadata_t sm) {
    End() endInst;
    SecondImpl<bit<8>, bit<9>>(endInst) secondInst;
    FirstImpl<bit<9>, bit<8>>(secondInst) firstInst;
    RedundantGeneric<bit<9>>() redInst;
    state start {
        firstInst.apply(9w37, 8w19, meta.a, meta.b);
        redInst.apply(9w1);
        transition accept;
    }
}

control Verify(inout Headers hdr, inout Meta meta) { apply {} }
control Compute(inout Headers hdr, inout Meta meta) { apply {} }
control IngressImpl(inout Headers hdr, inout Meta meta, inout standard_metadata_t sm) { apply {} }
control EgressImpl(inout Headers hdr, inout Meta meta, inout standard_metadata_t sm) { apply {} }
control DeparserImpl(packet_out pkt, in Headers hdr) { apply {} }

V1Switch(P(), Verify(), IngressImpl(), EgressImpl(), Compute(), DeparserImpl()) main;
