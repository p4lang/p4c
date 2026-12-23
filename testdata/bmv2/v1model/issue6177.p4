/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>
#ifdef CHECK_PRIORITY
#include <testgen.p4>
#endif

header hdr {
    bit<16> t;
    bit<8> l;
}

struct Header_t {
    hdr h;
}
struct Meta_t {}

parser p(packet_in b, out Header_t h, inout Meta_t m, inout standard_metadata_t sm) {
    state start {
        b.extract(h.h);
        transition accept;
    }
}

control vrfy(inout Header_t h, inout Meta_t m) { apply {} }
control update(inout Header_t h, inout Meta_t m) { apply {} }
control egress(inout Header_t h, inout Meta_t m, inout standard_metadata_t sm) { apply {} }
control deparser(packet_out b, in Header_t h) { apply { b.emit(h.h); } }

control ingress(inout Header_t h, inout Meta_t m, inout standard_metadata_t standard_meta) {
    action forward(bit<9> port) { standard_meta.egress_spec = port; }

    table t_ternary {
        key = { h.h.t : ternary; }
        actions = { forward; }
        default_action = forward(0);
        const entries = {
            0x0001 &&& 0x000F : forward(1) @priority(3);
            0x1181            : forward(2);
            0x1001 &&& 0xF00F : forward(3) @priority(1);
        }
    }

    table t_mixed {
        key = {
            h.h.t : lpm;
            h.h.l : ternary;
        }
        actions = { forward; }
        default_action = forward(0);
        const entries = {
            (0x1000 &&& 0xF000, 0x01 &&& 0x0F) : forward(1);
            (0x1180 &&& 0xFFF0, 0x01 &&& 0x0F) : forward(2);
        }
    }

    apply {
        if (h.h.t == 0x1181 && h.h.l == 0x11) {
            // Source order wins over the longer prefix in a mixed table.
            t_mixed.apply();
        } else {
            t_ternary.apply();
        }
#ifdef CHECK_PRIORITY
        if (h.h.t == 0x1181) {
            testgen_assert(standard_meta.egress_spec == (h.h.l == 0x11 ? 9w1 : 9w3));
        }
#endif
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
