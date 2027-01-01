/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <psa.p4>
#include "common_headers.p4"

struct metadata {
}

struct headers {
    ethernet_t ethernet;
}

parser IngressParserImpl(packet_in buffer,
                         out headers parsed_hdr,
                         inout metadata user_meta,
                         in psa_ingress_parser_input_metadata_t istd,
                         in empty_t resubmit_meta,
                         in empty_t recirculate_meta) {
    state start {
        buffer.extract(parsed_hdr.ethernet);
        transition accept;
    }
}

parser EgressParserImpl(packet_in buffer,
                        out headers parsed_hdr,
                        inout metadata user_meta,
                        in psa_egress_parser_input_metadata_t istd,
                        in empty_t normal_meta,
                        in empty_t clone_i2e_meta,
                        in empty_t clone_e2e_meta) {
    state start {
        buffer.extract(parsed_hdr.ethernet);
        transition accept;
    }
}

control ingress(inout headers hdr,
                inout metadata user_meta,
                in    psa_ingress_input_metadata_t  istd,
                inout psa_ingress_output_metadata_t ostd) {
    Register<bit<32>, bit<32>>(8) reg;

    action set_dst(bit<48> x, bit<48> y) {
        hdr.ethernet.dstAddr = x - y;
    }

    action set_src(bit<48> x, bit<48> y) {
        hdr.ethernet.srcAddr = x - y;
    }

    table tbl_named {
        key = {
            istd.ingress_port : exact;
        }
        actions = { set_dst; NoAction; }
        default_action = set_dst(y = 1, x = 8);
        const entries = {
            (PortId_t)PORT0 : set_dst(y = 1, x = 8);
        }
        size = 100;
    }

    table tbl_positional {
        key = {
            istd.ingress_port : exact;
        }
        actions = { set_src; NoAction; }
        default_action = set_src(8, 1);
        const entries = {
            (PortId_t)PORT0 : set_src(8, 1);
        }
        size = 100;
    }

    apply {
        tbl_named.apply();
        tbl_positional.apply();
        send_to_port(ostd, (PortId_t) PORT1);
        reg.write(value = 32w5, index = 32w1);
        reg.write(32w2, 32w6);
    }
}

control egress(inout headers hdr,
               inout metadata user_meta,
               in    psa_egress_input_metadata_t  istd,
               inout psa_egress_output_metadata_t ostd) {
    apply { }
}

control IngressDeparserImpl(packet_out packet,
                            out empty_t clone_i2e_meta,
                            out empty_t resubmit_meta,
                            out empty_t normal_meta,
                            inout headers hdr,
                            in metadata meta,
                            in psa_ingress_output_metadata_t istd) {
    apply {
        packet.emit(hdr.ethernet);
    }
}

control EgressDeparserImpl(packet_out packet,
                           out empty_t clone_e2e_meta,
                           out empty_t recirculate_meta,
                           inout headers hdr,
                           in metadata meta,
                           in psa_egress_output_metadata_t istd,
                           in psa_egress_deparser_input_metadata_t edstd) {
    apply {
        packet.emit(hdr.ethernet);
    }
}

IngressPipeline(IngressParserImpl(), ingress(), IngressDeparserImpl()) ip;

EgressPipeline(EgressParserImpl(), egress(), EgressDeparserImpl()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
