/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>
header H { bit<8> x; }
header Result {
    bit<8> push_unknown;
    bit<8> push_vacated;
    bit<8> push_valid;
    bit<8> push_invalid;
    bit<8> pop_unknown;
    bit<8> pop_vacated;
    bit<8> pop_valid;
    bit<8> pop_invalid;
}
struct Headers { Result r; H[4] a; H[4] b; }
struct Meta {}
parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract(h.r);
        transition accept;
    }
}
control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        // The conditions read an invalid header, so the validity set in the branch is unknown.
        // BMv2 reads 0, so it takes the first branch and skips the second one.
        if (h.a[0].x == 0) { h.a[0].setValid(); }
        h.a[1].setValid();
        h.a[1].x = 7;
        // h.a[2] stays invalid and moves into a valid slot.
        h.a[3].setValid();
        h.a[3].x = 9;
        h.a.push_front(1);
        h.r.push_vacated = h.a[0].isValid() ? 8w1 : 2;
        h.r.push_unknown = h.a[1].isValid() ? 8w1 : 2;
        h.r.push_valid = h.a[2].isValid() ? h.a[2].x : 2;
        h.r.push_invalid = h.a[3].isValid() ? 8w1 : 2;

        if (h.b[3].x != 0) { h.b[3].setValid(); }
        h.b[2].setValid();
        h.b[2].x = 7;
        // h.b[1] stays invalid and moves into a valid slot.
        h.b[0].setValid();
        h.b[0].x = 9;
        h.b.pop_front(1);
        h.r.pop_invalid = h.b[0].isValid() ? 8w1 : 2;
        h.r.pop_valid = h.b[1].isValid() ? h.b[1].x : 2;
        h.r.pop_unknown = h.b[2].isValid() ? 8w1 : 2;
        h.r.pop_vacated = h.b[3].isValid() ? 8w1 : 2;
        sm.egress_spec = 0;
    }
}
control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }
control V(inout Headers h, inout Meta m) { apply {} }
control U(inout Headers h, inout Meta m) { apply {} }
control D(packet_out p, in Headers h) { apply { p.emit(h.r); } }
V1Switch(P(), V(), I(), E(), U(), D()) main;
