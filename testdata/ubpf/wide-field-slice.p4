/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/// Assigning bits of a field wider than 32 bits must not change its other bits.

#include <core.p4>
#include <ubpf_model.p4>

header fields_t {
    bit<48> f48;
    bit<64> f64;
}

struct Headers_t {
    fields_t fields;
}

struct metadata {}

parser prs(packet_in p, out Headers_t headers, inout metadata meta,
           inout standard_metadata std_meta) {
    state start {
        p.extract(headers.fields);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    apply {
        headers.fields.f48[31:24] = 0xAB;
        headers.fields.f64[31:0] = 0xCDCDCDCD;
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.fields);
    }
}

ubpf(prs(), pipe(), dprs()) main;
