/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <ubpf_model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct Headers_t {
    ethernet_t ethernet;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.ethernet);
        transition accept;
    }
}

// The control names its headers parameter differently from the parser.
control pipe(inout Headers_t hdr, inout metadata meta, inout standard_metadata std_meta) {
    action set_dst(bit<48> dst) {
        hdr.ethernet.srcAddr = hdr.ethernet.dstAddr;
        hdr.ethernet.dstAddr = dst;
    }

    table tbl {
        actions = { set_dst; }
        default_action = set_dst(0x0a0b0c0d0e0f);
    }

    apply {
        tbl.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply { packet.emit(headers.ethernet); }
}

ubpf(prs(), pipe(), dprs()) main;
