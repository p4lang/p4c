// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
    bit<32> b;
    bit<32> c;
}

struct Headers_t {
    hdr_t h;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    action sub_b(bit<32> x, bit<32> y) {
        headers.h.b = x - y;
    }

    action sub_c(bit<32> x, bit<32> y) {
        headers.h.c = x - y;
    }

    table tbl_const {
        key = { headers.h.a : exact; }
        actions = { sub_b; }
        default_action = sub_b(y = 2, x = 3);
        const entries = {
            (0x1) : sub_b(y = 1, x = 8);
        }
    }

    table tbl_control {
        key = { headers.h.a : exact; }
        actions = { sub_c; }
        default_action = sub_c(y = 2, x = 9);
    }

    apply {
        tbl_const.apply();
        tbl_control.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply { packet.emit(headers.h); }
}

ubpf(prs(), pipe(), dprs()) main;
