/*
 * Copyright 2019 Orange
 * SPDX-FileCopyrightText: 2019 Orange
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#define UBPF_MODEL_VERSION 20200515
#include <ubpf_model.p4>

@ethernetaddress typedef bit<48> EthernetAddress;

// standard Ethernet header
header Ethernet_h
{
    EthernetAddress dstAddr;
    EthernetAddress srcAddr;
    bit<16> etherType;
}

// Fields wider than 64 bits, and unaligned ones that the parser cannot read with one load and mask.
// The comments give the bit offset of each field.
header Wide_h
{
    bit<3>  prefix;  //   0
    bit<72> a;       //   3
    bit<68> b;       //  75, not a multiple of 8 bits wide
    bit<1>  tail;    // 143
    bit<2>  c;       // 144
    bit<32> d;       // 146, as wide as its C type
    bit<63> e;       // 178, in nine bytes
    bit<7>  f;       // 241
}

// Fields that start and end in the middle of a byte.
header Unaligned_h
{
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
}

struct Headers_t
{
    Ethernet_h ethernet;
    Wide_h wide;
    Unaligned_h unaligned;
}

struct metadata {
    bit<16> etherType;
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            0x88B5: parse_unaligned;
            default: accept;
        }
    }

    state parse_unaligned {
        p.extract(headers.wide);
        p.extract(headers.unaligned);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {

    action fill_metadata() {
        meta.etherType = headers.ethernet.etherType;
    }

    table tbl {
        key = {
            headers.ethernet.etherType : exact;
        }
        actions = {
            fill_metadata;
            NoAction;
        }
    }

    action change_etherType() {
        // set etherType to IPv6. Just to show that metadata works.
        headers.ethernet.etherType = 0x86DD;
    }

    table meta_based_tbl {
        key = {
            meta.etherType : exact;
        }
        actions = {
            change_etherType;
            NoAction;
        }
    }

    apply {
        if (headers.unaligned.isValid()) {
            // The cast keeps only the last 3 bits of f.
            headers.unaligned.d = (bit<3>) headers.unaligned.f;
            // Only true if e does not contain a bit of the field before it.
            if (headers.wide.e == 0x7fffffffffffffff) {
                headers.wide.f = 0;
            }
        } else {
            // A packet without a matching entry leaves the program here, without the deparser.
            tbl.apply();
            meta_based_tbl.apply();
        }
    }

}

control DeparserImpl(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.ethernet);
        // In the reverse order, so that a field that is not written shows up in the packet test.
        packet.emit(headers.unaligned);
        packet.emit(headers.wide);
    }
}

ubpf(prs(), pipe(), DeparserImpl()) main;

