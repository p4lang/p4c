/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The results of dmeter.execute() and hash0.get_hash() are not used. The
// action of the entry that matched sets the Ethernet source address.

#include <core.p4>
#include <bmv2/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct metadata_t {
}

struct headers_t {
    ethernet_t ethernet;
}

parser MainParserImpl(packet_in pkt,
                      out headers_t hdr,
                      inout metadata_t user_meta,
                      in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition accept;
    }
}

control MainControlImpl(inout headers_t hdr,
                        inout metadata_t user_meta,
                        in pna_main_input_metadata_t istd,
                        inout pna_main_output_metadata_t ostd) {
    DirectMeter(PNA_MeterType_t.PACKETS) dmeter;
    Hash<bit<16>>(PNA_HashAlgorithm_t.CRC16) hash0;

    action set_src(bit<48> src) {
        PNA_MeterColor_t unused = dmeter.execute();
        hdr.ethernet.src = src;
    }

    table metered {
        key = { hdr.ethernet.dst: exact; }
        actions = { set_src; NoAction; }
        pna_direct_meter = dmeter;
        default_action = NoAction();
    }

    apply {
        send_to_port((PortId_t) 1);
        hash0.get_hash({ hdr.ethernet.dst });
        metered.apply();
    }
}

control MainDeparserImpl(packet_out pkt,
                         inout headers_t hdr,
                         in metadata_t user_meta,
                         in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
    }
}

PNA_NIC(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
