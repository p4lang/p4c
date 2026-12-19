/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// pna_nic counts every hit of a table entry and no miss. So every action of a
// table with pna_direct_counter, except NoAction, must call count(), and
// count() in the default action counts nothing on a miss.

#include <core.p4>
#include <bmv2/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

parser MainParserImpl(packet_in packet,
                      out headers_t hdr,
                      inout metadata_t meta,
                      in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract(hdr.ethernet);
        transition accept;
    }
}

control MainControlImpl(inout headers_t hdr,
                        inout metadata_t meta,
                        in pna_main_input_metadata_t istd,
                        inout pna_main_output_metadata_t ostd) {
    DirectCounter<bit<32>>(PNA_CounterType_t.PACKETS) dcounter;

    action forward(PortId_t port) {
        dcounter.count();
        send_to_port(port);
    }

    action set_type(bit<16> value) {
        hdr.ethernet.etherType = value;
    }

    table counted {
        key = { hdr.ethernet.dst: exact; }
        actions = { forward; set_type; }
        default_action = forward((PortId_t) 1);
        pna_direct_counter = dcounter;
    }

    apply {
        counted.apply();
    }
}

control MainDeparserImpl(packet_out packet,
                         inout headers_t hdr,
                         in metadata_t meta,
                         in pna_main_output_metadata_t ostd) {
    apply {
        packet.emit(hdr.ethernet);
    }
}

PNA_NIC(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
