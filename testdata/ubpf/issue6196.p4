/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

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

parser prs(packet_in p, out Headers_t headers, inout metadata meta,
           inout standard_metadata std_meta) {
    state start {
        p.extract(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    action sub(bit<32> x, bit<32> y) {
        headers.h.a = x - y;
    }

    table tbl {
        actions = { sub; }
        default_action = sub(y = 1, x = 8);
    }

    apply {
        tbl.apply();
        headers.h.b = (bit<32>)csum_replace2(new = 16w2, old = 16w1, csum = 16w0x1234);
        headers.h.c = (bit<32>)csum_replace2(16w0x1234, 16w1, 16w2);
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply { packet.emit(headers.h); }
}

ubpf(prs(), pipe(), dprs()) main;
