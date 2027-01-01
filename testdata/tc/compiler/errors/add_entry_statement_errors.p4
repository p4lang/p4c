/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */

// add_entry() called outside an action: the compiler must report it and stop,
// not run on into a null action context.
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

parser MainParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t meta,
                      in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action peer(bit<8> p) {
        hdr.ethernet.etherType = 16w1;
    }
    table t {
        key = {
            hdr.ethernet.dstAddr[7:0] : exact;
        }
        actions = {
            peer;
        }
        add_on_miss = true;
        default_action = peer(8w1);
    }
    apply {
        add_entry("peer", { 8w2 }, (ExpireTimeProfileId_t) 1);
        t.apply();
    }
}

control MainDeparserImpl(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                         in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
    }
}

PNA_NIC(MainParserImpl(), ingress(), MainDeparserImpl()) main;
