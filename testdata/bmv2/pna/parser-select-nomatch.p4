/*
 * SPDX-FileCopyrightText: 2026 Sanket Jadhav
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <bmv2/pna.p4>

header ByteHeader { bit<8> kind; }
struct PacketHeaders { ByteHeader byte; }
struct Scratch { }

parser MainParser(packet_in packet, out PacketHeaders hdr, inout Scratch meta,
                  in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
        }
    }
}

control MainControl(inout PacketHeaders hdr, inout Scratch meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.NoMatch) {
            send_to_port((PortId_t) 1);
        } else {
            send_to_port((PortId_t) 2);
        }
    }
}

control MainDeparser(packet_out packet, inout PacketHeaders hdr, in Scratch meta,
                     in pna_main_output_metadata_t ostd) {
    apply { packet.emit(hdr.byte); }
}

PNA_NIC(MainParser(), MainControl(), MainDeparser()) main;
