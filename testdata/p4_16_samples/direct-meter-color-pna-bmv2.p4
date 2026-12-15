/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The action of the entry that matched calls DirectMeter.execute() and
// writes the color to the EtherType: GREEN 1, YELLOW 2, RED 3.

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
    DirectMeter(PNA_MeterType_t.PACKETS) dmeter;

    action color_it() {
        PNA_MeterColor_t color = dmeter.execute();
        if (color == PNA_MeterColor_t.GREEN) {
            hdr.ethernet.etherType = 1;
        } else if (color == PNA_MeterColor_t.YELLOW) {
            hdr.ethernet.etherType = 2;
        } else if (color == PNA_MeterColor_t.RED) {
            hdr.ethernet.etherType = 3;
        }
    }

    table metered {
        key = { hdr.ethernet.dst: exact; }
        actions = { color_it; NoAction; }
        pna_direct_meter = dmeter;
        default_action = NoAction();
    }

    apply {
        send_to_port((PortId_t) 1);
        metered.apply();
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
