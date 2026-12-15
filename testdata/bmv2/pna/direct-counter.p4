/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// A table with a DirectCounter. The action that entries use calls count();
// the @defaultonly action of a miss does not, and a miss is not counted. The
// STF test reads the counter of each entry.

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
    DirectCounter<bit<32>>(PNA_CounterType_t.PACKETS_AND_BYTES) dcounter;

    action forward(PortId_t port) {
        dcounter.count();
        send_to_port(port);
    }

    action mark_miss() {
        hdr.ethernet.etherType = 0xffff;
    }

    table counted {
        key = { hdr.ethernet.dst: exact; }
        actions = { forward; @defaultonly mark_miss; }
        default_action = mark_miss();
        pna_direct_counter = dcounter;
    }

    apply {
        send_to_port((PortId_t) 1);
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
