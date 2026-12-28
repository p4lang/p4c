// SPDX-FileCopyrightText: 2026 Anant Kumar
//
// SPDX-License-Identifier: Apache-2.0

// A uBPF table can have only one LPM key field.

#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
    bit<32> b;
}

struct Headers_t {
    hdr_t h;
}

struct metadata {}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    table tbl {
        key = {
            headers.h.a : lpm;
            headers.h.b : lpm;
        }
        actions = { NoAction; }
    }

    apply { tbl.apply(); }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply { packet.emit(headers.h); }
}

ubpf(prs(), pipe(), dprs()) main;
