/*
 * SPDX-FileCopyrightText: 2022 Open Networking Foundation
 * SPDX-FileCopyrightText: 2022 Orange
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <psa.p4>
#include "common_headers.p4"

/// The comments give the bit offset of each field.
header unaligned_t {
    bit<1>  a;  //   0
    bit<9>  b;  //   1, ends in the middle of a byte
    bit<4>  c;  //  10
    bit<3>  d;  //  14, crosses a byte boundary
    bit<12> e;  //  17, ends in the middle of a byte
    bit<8>  f;  //  29
    bit<6>  g;  //  37, crosses a byte boundary
    bit<12> h;  //  43, ends in the middle of a byte
    bit<10> i;  //  55, its last byte crosses a byte boundary
    bit<7>  j;  //  65
    bit<3>  k;  //  72
    bit<33> l;  //  75, ends in the middle of a byte
    bit<20> m;  // 108
}

struct metadata {
}

struct headers {
    ethernet_t       ethernet;
    ipv4_t           ipv4;
    unaligned_t      unaligned;
}


parser IngressParserImpl(packet_in buffer,
                         out headers parsed_hdr,
                         inout metadata meta,
                         in psa_ingress_parser_input_metadata_t istd,
                         in empty_t resubmit_meta,
                         in empty_t recirculate_meta)
{
    state start {
        buffer.extract(parsed_hdr.ethernet);
        transition select(parsed_hdr.ethernet.etherType) {
            0x0800: parse_ipv4;
            0x88B5: parse_unaligned;
            default: accept;
        }
    }

    state parse_ipv4 {
        buffer.extract(parsed_hdr.ipv4);
        transition accept;
    }

    state parse_unaligned {
        buffer.extract(parsed_hdr.unaligned);
        transition accept;
    }
}

parser EgressParserImpl(packet_in buffer,
                        out headers parsed_hdr,
                        inout metadata meta,
                        in psa_egress_parser_input_metadata_t istd,
                        in empty_t normal_meta,
                        in empty_t clone_i2e_meta,
                        in empty_t clone_e2e_meta)
{
    state start {
        buffer.extract(parsed_hdr.ethernet);
        transition select(parsed_hdr.ethernet.etherType) {
            0x0800: parse_ipv4;
            0x88B5: parse_unaligned;
            default: accept;
        }
    }

    state parse_ipv4 {
        buffer.extract(parsed_hdr.ipv4);
        transition accept;
    }

    state parse_unaligned {
        buffer.extract(parsed_hdr.unaligned);
        transition accept;
    }
}

control ingress(inout headers hdr,
                inout metadata meta,
                in    psa_ingress_input_metadata_t  istd,
                inout psa_ingress_output_metadata_t ostd)
{

    action do_forward(PortId_t egress_port) {
        send_to_port(ostd, egress_port);
    }

    table tbl_fwd {
        key = {
            istd.ingress_port : exact;
        }
        actions = { do_forward; NoAction; }
        default_action = do_forward((PortId_t) PORT1);
        size = 100;
    }

    apply {
        tbl_fwd.apply();
        if (hdr.unaligned.isValid()) {
            // The cast keeps only the last 3 bits of f.
            hdr.unaligned.d = (bit<3>) hdr.unaligned.f;
        }
    }
}

control egress(inout headers hdr,
               inout metadata meta,
               in    psa_egress_input_metadata_t  istd,
               inout psa_egress_output_metadata_t ostd)
{
    apply { }
}

control IngressDeparserImpl(packet_out packet,
                            out empty_t clone_i2e_meta,
                            out empty_t resubmit_meta,
                            out empty_t normal_meta,
                            inout headers hdr,
                            in metadata meta,
                            in psa_ingress_output_metadata_t istd)
{
    apply {
        packet.emit(hdr.ethernet);
        packet.emit(hdr.ipv4);
        packet.emit(hdr.unaligned);
    }
}

control EgressDeparserImpl(packet_out packet,
                           out empty_t clone_e2e_meta,
                           out empty_t recirculate_meta,
                           inout headers hdr,
                           in metadata meta,
                           in psa_egress_output_metadata_t istd,
                           in psa_egress_deparser_input_metadata_t edstd)
{
    apply {
        packet.emit(hdr.ethernet);
        packet.emit(hdr.ipv4);
        packet.emit(hdr.unaligned);
    }
}

IngressPipeline(IngressParserImpl(),
                ingress(),
                IngressDeparserImpl()) ip;

EgressPipeline(EgressParserImpl(),
               egress(),
               EgressDeparserImpl()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
