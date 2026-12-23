/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Indexed PNA Counters of all three counter types.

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
    Counter<bit<32>, bit<8>>(4, PNA_CounterType_t.PACKETS) packets;
    Counter<bit<32>, bit<8>>(4, PNA_CounterType_t.BYTES) bytes;
    Counter<bit<32>, bit<8>>(4, PNA_CounterType_t.PACKETS_AND_BYTES) both;

    action count_and_forward(PortId_t port) {
        packets.count(hdr.ethernet.dst[7:0]);
        send_to_port(port);
    }

    table forwarding {
        key = { hdr.ethernet.dst: exact; }
        actions = { count_and_forward; }
        default_action = count_and_forward((PortId_t) 1);
    }

    apply {
        forwarding.apply();
        bytes.count(hdr.ethernet.dst[7:0]);
        both.count(hdr.ethernet.dst[7:0]);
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
