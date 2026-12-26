/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header Kind { bit<8> kind; }
header Result { bit<8> code; }
header Byte { bit<8> x; }
header Var { varbit<16> data; }

struct Headers {
    Kind k;
    Result r;
    Byte b;
    Var v;
    Byte[1] stack;
}

struct Meta {}

parser Sub(packet_in packet, out Byte b) {
    state start {
        packet.extract(b);
        transition accept;
    }
}

// Each state writes r.code, runs an operation that may reject, then writes r.code again.
// When the operation rejects, the first write is the one the deparser must emit.
parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    Sub() sub;

    state start {
        packet.extract(h.k);
        h.r.setValid();
        transition select(h.k.kind) {
            1: fixed_extract;
            2: varbit_extract;
            3: skip;
            4: peek;
            5: check;
            6: stack_next;
            7: sub_parser;
            default: accept;
        }
    }

    state fixed_extract {
        h.r.code = 1;
        packet.extract(h.b);
        h.r.code = 0xff;
        transition accept;
    }

    state varbit_extract {
        h.r.code = 2;
        packet.extract(h.v, 16);
        h.r.code = 0xff;
        transition accept;
    }

    state skip {
        h.r.code = 3;
        packet.advance(16);
        h.r.code = 0xff;
        transition accept;
    }

    state peek {
        h.r.code = 4;
        h.r.code = packet.lookahead<bit<8>>();
        transition accept;
    }

    state check {
        packet.extract(h.b);
        h.r.code = 5;
        verify(h.b.x == 0, error.NoMatch);
        h.r.code = 0xff;
        transition accept;
    }

    state stack_next {
        packet.extract(h.stack.next);
        h.r.code = 6;
        packet.extract(h.stack.next);
        h.r.code = 0xff;
        transition accept;
    }

    state sub_parser {
        h.r.code = 7;
        sub.apply(packet, h.b);
        h.r.code = 0xff;
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply { sm.egress_spec = 0; }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {}
}

control Verify(inout Headers h, inout Meta m) {
    apply {}
}

control Update(inout Headers h, inout Meta m) {
    apply {}
}

control D(packet_out packet, in Headers h) {
    apply { packet.emit(h.r); }
}

V1Switch(P(), Verify(), I(), E(), Update(), D()) main;
