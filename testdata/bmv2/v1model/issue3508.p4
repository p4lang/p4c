/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Copies whole headers to and from a header stack element with a run-time index.

#include <core.p4>
#include <v1model.p4>

header Op {
    bit<7> pad;
    bit<1> index;  // Always in range for a stack of two headers.
}

header Value {
    bit<8> data;
}

struct Headers {
    Op       op;
    Value    value;
    Value[2] stack;
}

struct Meta {}

parser p(packet_in b, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        b.extract(h.op);
        b.extract(h.value);
        b.extract(h.stack.next);
        b.extract(h.stack.next);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta m) { apply {} }
control update(inout Headers h, inout Meta m) { apply {} }

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        // Swap h.value and the selected element.
        Value tmp = h.stack[h.op.index];
        h.stack[h.op.index] = h.value;
        h.value = tmp;
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }

control deparser(packet_out b, in Headers h) {
    apply {
        b.emit(h);
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
