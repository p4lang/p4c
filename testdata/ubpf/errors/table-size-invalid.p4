// SPDX-FileCopyrightText: 2026 Anant Kumar
//
// SPDX-License-Identifier: Apache-2.0

// The size of a uBPF table must be between 1 and 65535.

#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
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
    table negative {
        key = { headers.h.a : exact; }
        actions = { NoAction; }
        size = -1;
    }

    table zero {
        key = { headers.h.a : exact; }
        actions = { NoAction; }
        size = 0;
    }

    table too_large {
        key = { headers.h.a : exact; }
        actions = { NoAction; }
        size = 65536;
    }

    table above_int {
        key = { headers.h.a : exact; }
        actions = { NoAction; }
        size = 2147483648;
    }

    apply {
        negative.apply();
        zero.apply();
        too_large.apply();
        above_int.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply { packet.emit(headers.h); }
}

ubpf(prs(), pipe(), dprs()) main;
