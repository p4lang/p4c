/*
 * SPDX-FileCopyrightText: 2022 Open Networking Foundation
 * SPDX-FileCopyrightText: 2022 Orange
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <psa.p4>
#include "common_headers.p4"

header crc_t {
    bit<4>  f1;
    bit<4>  f2;
    bit<32> f3;
    bit<32> f4;

    bit<32> crc;

    // Fields of every whole-byte width from 8 to 128 bits. Fields of up to 64 bits are in host byte
    // order and wider ones in network byte order, so the CRC32 code handles them separately.
    bit<8> f8;
    bit<16> f16;
    bit<24> f24;
    bit<32> f32;
    bit<40> f40;
    bit<48> f48;
    bit<56> f56;
    bit<64> f64;
    bit<72> f72;
    bit<80> f80;
    bit<88> f88;
    bit<96> f96;
    bit<104> f104;
    bit<112> f112;
    bit<120> f120;
    bit<128> f128;

    bit<32> small_crc;
    bit<32> wide_crc;
}

header clone_i2e_metadata_t {
}

struct empty_metadata_t {
}

struct metadata {
}

struct headers {
    ethernet_t ethernet;
    crc_t     crc;
}

parser IngressParserImpl(
    packet_in buffer,
    out headers parsed_hdr,
    inout metadata user_meta,
    in psa_ingress_parser_input_metadata_t istd,
    in empty_metadata_t resubmit_meta,
    in empty_metadata_t recirculate_meta)
{
    state start {
        transition parse_ethernet;
    }
    state parse_ethernet {
        buffer.extract(parsed_hdr.ethernet);
        transition parse_crc;
    }
    state parse_crc {
        buffer.extract(parsed_hdr.crc);
        transition accept;
    }
}


control ingress(inout headers hdr,
                inout metadata user_meta,
                in  psa_ingress_input_metadata_t  istd,
                inout psa_ingress_output_metadata_t ostd)
{
    Hash<bit<32>>(PSA_HashAlgorithm_t.CRC32) h;

    apply {
        send_to_port(ostd, (PortId_t) PORT1);

        hdr.crc.crc = h.get_hash({hdr.crc.f1, hdr.crc.f2, hdr.crc.f3, hdr.crc.f4});
        hdr.crc.small_crc = h.get_hash({
            hdr.crc.f8, hdr.crc.f16, hdr.crc.f24, hdr.crc.f32,
            hdr.crc.f40, hdr.crc.f48, hdr.crc.f56, hdr.crc.f64
        });
        hdr.crc.wide_crc = h.get_hash({
            hdr.crc.f72, hdr.crc.f80, hdr.crc.f88, hdr.crc.f96,
            hdr.crc.f104, hdr.crc.f112, hdr.crc.f120, hdr.crc.f128
        });
    }
}

control IngressDeparserImpl(
    packet_out packet,
    out clone_i2e_metadata_t clone_i2e_meta,
    out empty_metadata_t resubmit_meta,
    out metadata normal_meta,
    inout headers parsed_hdr,
    in metadata meta,
    in psa_ingress_output_metadata_t istd)
{
    apply {
        packet.emit(parsed_hdr.ethernet);
        packet.emit(parsed_hdr.crc);
    }
}

parser EgressParserImpl(
    packet_in buffer,
    out headers parsed_hdr,
    inout metadata user_meta,
    in psa_egress_parser_input_metadata_t istd,
    in metadata normal_meta,
    in clone_i2e_metadata_t clone_i2e_meta,
    in empty_metadata_t clone_e2e_meta)
{
    state start {
        transition accept;
    }
}

control egress(inout headers hdr,
               inout metadata user_meta,
               in  psa_egress_input_metadata_t  istd,
               inout psa_egress_output_metadata_t ostd)
{
    apply {}
}

control EgressDeparserImpl(
    packet_out packet,
    out empty_metadata_t clone_e2e_meta,
    out empty_metadata_t recirculate_meta,
    inout headers parsed_hdr,
    in metadata meta,
    in psa_egress_output_metadata_t istd,
    in psa_egress_deparser_input_metadata_t edstd)
{
    apply {}
}

IngressPipeline(IngressParserImpl(),
                ingress(),
                IngressDeparserImpl()) ip;

EgressPipeline(EgressParserImpl(),
               egress(),
               EgressDeparserImpl()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
