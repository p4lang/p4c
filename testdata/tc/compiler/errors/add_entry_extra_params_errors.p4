/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */

// add_entry() with a parameter literal holding more members than the named
// action has parameters: the compiler must report the mismatch and stop, not
// index past the action's parameter list.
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
    AddEntryErrorStatus_t st;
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
    action dflt() {
        meta.st = add_entry("peer", { 8w2, 8w3 }, (ExpireTimeProfileId_t) 1);
    }
    table t {
        key = {
            hdr.ethernet.dstAddr[7:0] : exact;
        }
        actions = {
            peer;
            dflt;
        }
        add_on_miss = true;
        default_action = dflt();
    }
    apply {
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
