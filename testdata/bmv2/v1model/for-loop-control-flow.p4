/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>
header H {
    bit<8> n;
    bit<8> zero;
    bit<8> skipped;
    bit<8> nested;
    bit<8> wrapped;
    bit<8> index;
    bit<8> unknown_bound;
    bit<8> unknown_break;
    bit<8> kept;
}
header Unparsed { bit<8> x; }
struct Headers { H h; Unparsed u; }
struct Meta {}
parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract(h.h);
        transition accept;
    }
}
control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    action loops() {
        // The body never runs, but the initialization does.
        h.h.zero = 1;
        for (h.h.index = h.h.n | 1; h.h.index == 0; h.h.index = h.h.index + 1) {
            h.h.zero = 2;
        }
        // The update still runs after a continue.
        h.h.skipped = 0;
        for (bit<8> i = 0; i < (h.h.n & 7); i = i + 1) {
            if (i == 2) { continue; }
            h.h.skipped = h.h.skipped + 1;
        }
        // The break only leaves the inner loop.
        h.h.nested = 0;
        for (bit<8> i = 0; i < (h.h.n & 3); i = i + 1) {
            for (bit<8> j = 0; j < (h.h.n & 4); j = j + 1) {
                if (j == i) { break; }
                h.h.nested = h.h.nested + 1;
            }
            h.h.nested = h.h.nested + 16;
        }
        // The 3-bit index wraps around: 0, 3, 6, 1, 4, then 7.
        h.h.wrapped = 0;
        for (bit<3> i = 0; i < 7; i = i + 3) {
            h.h.wrapped = h.h.wrapped + 1;
        }
        // The header is invalid, so it is unknown how often these loops run.
        h.h.kept = 0;
        h.h.unknown_bound = 0;
        for (bit<8> i = 0; i < h.u.x; i = i + 1) {
            h.h.unknown_bound = h.h.unknown_bound + 1;
        }
        h.h.unknown_break = 0;
        for (bit<8> i = 0; i < (h.h.n & 3); i = i + 1) {
            if (h.u.x == i) { break; }
            h.h.unknown_break = h.h.unknown_break + 1;
        }
        h.h.kept = h.h.kept + 1;
    }
    apply {
        loops();
        sm.egress_spec = 0;
    }
}
control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
control V(inout Headers h, inout Meta m) { apply {} }
control U(inout Headers h, inout Meta m) { apply {} }
control D(packet_out p, in Headers h) { apply { p.emit(h.h); } }
V1Switch(P(), V(), I(), E(), U(), D()) main;
