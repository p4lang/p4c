/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

struct Header_t {}
struct Meta_t {}

parser p(packet_in b, out Header_t h, inout Meta_t m, inout standard_metadata_t sm) {
    state start { transition accept; }
}

control vrfy(inout Header_t h, inout Meta_t m) { apply {} }
control update(inout Header_t h, inout Meta_t m) { apply {} }
control egress(inout Header_t h, inout Meta_t m, inout standard_metadata_t sm) { apply {} }
control deparser(packet_out b, in Header_t h) { apply { } }

control ingress(inout Header_t h, inout Meta_t m, inout standard_metadata_t standard_meta) {
    action forward(bit<9> port) { standard_meta.egress_spec = port; }

    table t {
        key = { standard_meta.ingress_port : ternary; }
        actions = { forward; }
        default_action = forward(0);
        const entries = {
            1 : forward(1) @priority[1, 2];
            2 : forward(2) @priority[true];
            3 : forward(3) @priority[rank=3];
            4 : forward(4) @priority(2147483648);
        }
    }

    apply { t.apply(); }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
