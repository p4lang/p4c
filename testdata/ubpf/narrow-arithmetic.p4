/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/// Arithmetic on fields whose width is not 8, 16, 32 or 64 bits wraps around at the field width,
/// both in conditions and in the values written back to the packet.

#include <core.p4>
#include <ubpf_model.p4>

header h_t {
    bit<3>  a;
    bit<3>  b;
    bit<2>  a_wrapped;
    bit<12> c;
    bit<4>  c_wrapped;
}

struct Headers_t {
    h_t h;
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
    apply {
        if (headers.h.a + 1 == 0) {
            headers.h.a_wrapped = 1;
        }
        if (headers.h.c + 1 == 0) {
            headers.h.c_wrapped = 1;
        }
        headers.h.a = headers.h.a + 1;
        headers.h.b = headers.h.b - 1;
        headers.h.c = headers.h.c + 1;
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.h);
    }
}

ubpf(prs(), pipe(), dprs()) main;
