/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/// The deparser writes back fields that start and end in the middle of a byte. The packet test
/// checks that every bit of such a header survives, also when the value of a field is too wide.

#include <core.p4>
#include <ubpf_model.p4>

/// The comments give the bit offset of each field.
header unaligned_t {
    bit<1>  a;  //   0
    bit<9>  b;  //   1, ends in the middle of a byte
    bit<4>  c;  //  10
    bit<3>  d;  //  14, crosses a byte boundary
    bit<12> e;  //  17, ends in the middle of a byte
    bit<8>  f;  //  29
    bit<6>  g;  //  37, crosses a byte boundary
    bit<12> h;  //  43, ends in the middle of a byte
    bit<10> i;  //  55, its last byte crosses a byte boundary
    bit<7>  j;  //  65
    bit<3>  k;  //  72
    bit<33> l;  //  75, ends in the middle of a byte
    bit<20> m;  // 108
    bit<3>  n;  // 128
    bit<72> o;  // 131, wider than 64 bits
    bit<5>  q;  // 203
}

struct Headers_t {
    unaligned_t unaligned;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.unaligned);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    apply {
        // The cast keeps only the last 3 bits of f.
        headers.unaligned.d = (bit<3>) headers.unaligned.f;
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.unaligned);
    }
}

ubpf(prs(), pipe(), dprs()) main;
