/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <bmv2/pna.p4>

header TestHeader { bit<8> kind; }
struct Headers { TestHeader test; }
struct Metadata { }

error { KindTwo, KindThree }

parser MainParserImpl(packet_in packet, out Headers hdr, inout Metadata meta,
                      in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract(hdr.test);
        verify(hdr.test.kind != 8w2, error.KindTwo);
        verify(hdr.test.kind != 8w3, error.KindThree);
        transition accept;
    }
}

control MainControlImpl(inout Headers hdr, inout Metadata meta,
                        in pna_main_input_metadata_t istd,
                        inout pna_main_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.KindTwo) {
            send_to_port((PortId_t) 2);
        } else if (istd.parser_error == error.KindThree) {
            send_to_port((PortId_t) 3);
        } else {
            send_to_port((PortId_t) 1);
        }
    }
}

control MainDeparserImpl(packet_out packet, inout Headers hdr, in Metadata meta,
                         in pna_main_output_metadata_t ostd) {
    apply { packet.emit(hdr.test); }
}

PNA_NIC(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
