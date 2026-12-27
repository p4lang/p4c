/*
 * SPDX-FileCopyrightText: 2026 Sanket Jadhav
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <bmv2/psa.p4>

header ByteHeader { bit<8> kind; }
struct PacketHeaders { ByteHeader byte; }
struct Scratch { }

parser IngressParseImpl(packet_in packet, out PacketHeaders hdr, inout Scratch meta,
                        in psa_ingress_parser_input_metadata_t istd,
                        in Scratch resubmit_meta, in Scratch recirculate_meta) {
    state start {
        packet.extract(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            8w3: accept;
        }
    }
}

control IngressControlImpl(inout PacketHeaders hdr, inout Scratch meta,
                           in psa_ingress_input_metadata_t istd,
                           inout psa_ingress_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.NoMatch) {
            send_to_port(ostd, (PortId_t) 1);
        } else {
            send_to_port(ostd, (PortId_t) 2);
        }
    }
}

control IngressDeparseImpl(packet_out packet,
                           out Scratch clone_i2e_meta, out Scratch resubmit_meta,
                           out Scratch normal_meta, inout PacketHeaders hdr, in Scratch meta,
                           in psa_ingress_output_metadata_t istd) {
    apply { packet.emit(hdr.byte); }
}

parser EgressParseImpl(packet_in packet, out PacketHeaders hdr, inout Scratch meta,
                       in psa_egress_parser_input_metadata_t istd,
                       in Scratch normal_meta, in Scratch clone_i2e_meta,
                       in Scratch clone_e2e_meta) {
    state start {
        packet.extract(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            8w2: accept;
        }
    }
}

control EgressControlImpl(inout PacketHeaders hdr, inout Scratch meta,
                          in psa_egress_input_metadata_t istd,
                          inout psa_egress_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.NoMatch) {
            hdr.byte.kind = 8w0xe3;
        }
    }
}

control EgressDeparseImpl(packet_out packet,
                          out Scratch clone_e2e_meta, out Scratch recirculate_meta,
                          inout PacketHeaders hdr, in Scratch meta,
                          in psa_egress_output_metadata_t istd,
                          in psa_egress_deparser_input_metadata_t edstd) {
    apply { packet.emit(hdr.byte); }
}

IngressPipeline(IngressParseImpl(), IngressControlImpl(), IngressDeparseImpl()) ip;
EgressPipeline(EgressParseImpl(), EgressControlImpl(), EgressDeparseImpl()) ep;
PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
