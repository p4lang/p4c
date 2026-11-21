/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <bmv2/psa.p4>

header TestHeader { bit<8> kind; }
struct Headers { TestHeader test; }
struct Metadata { }

error { UnexpectedKind }

parser IngressParse(packet_in packet, out Headers hdr, inout Metadata meta,
                    in psa_ingress_parser_input_metadata_t istd,
                    in Metadata resubmit_meta, in Metadata recirculate_meta) {
    state start {
        packet.extract(hdr.test);
        verify(hdr.test.kind == 8w1, error.UnexpectedKind);
        transition accept;
    }
}

control IngressImpl(inout Headers hdr, inout Metadata meta,
                    in psa_ingress_input_metadata_t istd,
                    inout psa_ingress_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.UnexpectedKind) {
            ingress_drop(ostd);
        } else {
            send_to_port(ostd, (PortId_t) 2);
        }
    }
}

control IngressDeparse(packet_out packet,
                       out Metadata clone_i2e_meta, out Metadata resubmit_meta,
                       out Metadata normal_meta, inout Headers hdr, in Metadata meta,
                       in psa_ingress_output_metadata_t istd) {
    apply { packet.emit(hdr.test); }
}

parser EgressParse(packet_in packet, out Headers hdr, inout Metadata meta,
                   in psa_egress_parser_input_metadata_t istd,
                   in Metadata normal_meta, in Metadata clone_i2e_meta,
                   in Metadata clone_e2e_meta) {
    state start {
        packet.extract(hdr.test);
        transition accept;
    }
}

control EgressImpl(inout Headers hdr, inout Metadata meta,
                   in psa_egress_input_metadata_t istd,
                   inout psa_egress_output_metadata_t ostd) {
    apply { }
}

control EgressDeparse(packet_out packet,
                      out Metadata clone_e2e_meta, out Metadata recirculate_meta,
                      inout Headers hdr, in Metadata meta,
                      in psa_egress_output_metadata_t istd,
                      in psa_egress_deparser_input_metadata_t edstd) {
    apply { packet.emit(hdr.test); }
}

IngressPipeline(IngressParse(), IngressImpl(), IngressDeparse()) ip;
EgressPipeline(EgressParse(), EgressImpl(), EgressDeparse()) ep;
PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
