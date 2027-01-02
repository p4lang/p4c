/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>
#ifdef CHECK_PRIORITY
#include <testgen.p4>
#endif

header hdr {
    bit<8>  e;
    bit<16> t;
    bit<8>  l;
    bit<8> r;
    bit<8>  v;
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

    action a() { standard_meta.egress_spec = 0; }
    action a_with_control_params(bit<9> x) { standard_meta.egress_spec = x; }


    table t_ternary {

  	key = {
            h.h.t : ternary;
        }

	actions = {
            a;
            a_with_control_params;
        }

	default_action = a;

        // test for priority swap
        // Note that here the matching entry with the _smallest_
        // numerical priority will win over any other matching entry,
        // so the 3rd entry in the list below will win over any
        // others that the packet matches.

        // Note that the @priority annotation was considered for
        // inclusion in the P4_16 language specification, but it was
        // decided against doing so, for simplicity.  It is a
        // non-standard annotation, and at least as of 2019-Apr-23 it
        // is implemented by p4c and used by BMv2 simple_switch to
        // determine the winning entry.
        const entries = {
            0x1111 &&& 0xF    : a_with_control_params(1) @priority(3);
            0x0181 &&& 0x0FFF : a_with_control_params(2);
            0x1181 &&& 0xF00F : a_with_control_params(3) @priority(1);
        }
    }

    table t_mixed {
        key = {
            h.h.t : lpm;
            h.h.l : ternary;
        }
        actions = { a; a_with_control_params; }
        default_action = a;
        const entries = {
            (0x1000 &&& 0xF000, 0x01 &&& 0x0F) : a_with_control_params(1);
            (0x1180 &&& 0xFFF0, 0x01 &&& 0x0F) : a_with_control_params(2);
        }
    }

    apply {
        if (h.h.l == 0x11) {
            // Source order wins over the longer prefix in a mixed table.
            t_mixed.apply();
        } else {
            t_ternary.apply();
        }
#ifdef CHECK_PRIORITY
        if (h.h.t == 0x1181) {
            testgen_assert(standard_meta.egress_spec == (h.h.l == 0x11 ? 9w1 : 9w3));
        } else if (h.h.t == 0x0181 && h.h.l != 0x11) {
            testgen_assert(standard_meta.egress_spec == 2);
        }
#endif
    }
}


V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
