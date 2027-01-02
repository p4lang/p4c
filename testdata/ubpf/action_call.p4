/*
 * Copyright 2019 Orange
 * SPDX-FileCopyrightText: 2019 Orange
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ubpf_model.p4>

header Wide_t {
    bit<128> value;
    bit<8>   low8;
}

struct Headers_t {
    Wide_t wide;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.wide);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {

    action RejectConditional(bit<1> condition) {
        if (condition == 1) {
            bit<1> tmp = 0;  // does not matter
        } else {
            bit<1> tmp = 0;  // does not matter
        }
    }

    action act_return() {
        mark_to_pass();
        return;
        bit<48> tmp = ubpf_time_get_ns();  // this should not be invoked.
    }

    action act_exit() {
        mark_to_pass();
        exit;
        bit<48> tmp = ubpf_time_get_ns();  // this should not be invoked.
    }

    table tbl_a {
        actions = { RejectConditional();
                    act_return();
                    act_exit();}
        default_action = RejectConditional(0);
    }

    // The packet matches if the low 64 bits of its value are those of the wide argument. The
    // low byte of the argument is then written to the packet. The only value of bit<0> is 0.
    action check_wide(bit<128> expected) {
        if (headers.wide.value[63:0] == expected[63:0] && (bit<0>)expected == 0) {
            headers.wide.low8 = (bit<8>)expected;
        }
    }

    table tbl_wide {
        actions = { check_wide(); }
        default_action = check_wide(128w0x112233445566778899aabbccddeeff42);
    }

    apply {
        tbl_wide.apply();
        tbl_a.apply();

        exit;
        return;
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.wide);
    }
}

ubpf(prs(), pipe(), dprs()) main;