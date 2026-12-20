// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

// Each header has a field that spans 3, 5, 6 or 7 bytes. Read with a single 4- or 8-byte
// load, the field in the last header (Span3) is read past the end of the packet, which
// the kernel verifier rejects. The unaligned 32-bit field in Span5 needs no mask: its
// mask, EBPF_MASK(u32, 32), shifts a u32 by 32. The filter passes a packet only if every
// field has its expected value.

#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

// value spans bytes 0-2.
header Span3 {
    bit<2>  pad;
    bit<16> value;
    bit<6>  tail;
}

// value spans bytes 0-4.
header Span5 {
    bit<4>  pad;
    bit<32> value;
    bit<4>  tail;
}

// value spans bytes 0-5.
header Span6 {
    bit<4>  pad;
    bit<40> value;
    bit<4>  tail;
}

// value spans bytes 0-6.
header Span7 {
    bit<4>  pad;
    bit<48> value;
    bit<4>  tail;
}

struct Headers_t {
    Ethernet ethernet;
    Span6    s6;
    Span7    s7;
    Span5    s5;
    Span3    s3;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract(headers.ethernet);
        p.extract(headers.s6);
        p.extract(headers.s7);
        p.extract(headers.s5);
        p.extract(headers.s3);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    apply {
        pass = headers.s3.value == 16w0x1234 &&
               headers.s5.value == 32w0x12345678 &&
               headers.s6.value == 40w0x123456789a &&
               headers.s7.value == 48w0x123456789abc;
    }
}

ebpfFilter(prs(), pipe()) main;
