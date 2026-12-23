// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <v1model.p4>

header H {
    bit<8> kind;
    int<8> code;
}
struct Headers { H h; }
struct Meta {}

parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract(h.h);
        transition select(h.h.code) {
            -8s1: hit;
            8s2 &&& -8s2: hit;
            default: accept;
        }
    }
    state hit {
        h.h.kind = 8w2;
        transition accept;
    }
}

control V(inout Headers h, inout Meta m) { apply {} }
control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply { sm.egress_spec = 1; }
}
control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
control D(packet_out p, in Headers h) { apply { p.emit(h.h); } }

V1Switch(P(), V(), I(), E(), V(), D()) main;
