// SPDX-FileCopyrightText: 2026 Bheemraj J K
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <t2na.p4>
#include "../common/headers.p4"
#include "../common/util.p4"

struct Headers {
    ethernet_h ethernet;
    ipv4_h ipv4;
    udp_h udp;
}

parser IngressParser(packet_in pkt, out Headers hdr, out empty_metadata_t md,
                     out ingress_intrinsic_metadata_t ig_intr_md) {
    state start {
        pkt.extract(ig_intr_md);
        pkt.advance(PORT_METADATA_SIZE);
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            ETHERTYPE_IPV4: parse_ipv4;
            default: accept;
        }
    }

    // Reuse the same header for nested IPv4 packets to trigger clear-on-write.
    @dont_unroll
    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        transition select(hdr.ipv4.protocol) {
            4: parse_ipv4;
            IP_PROTOCOLS_UDP: parse_udp;
            default: accept;
        }
    }

    state parse_udp {
        pkt.extract(hdr.udp);
        transition accept;
    }
}

control Ingress(inout Headers hdr, inout empty_metadata_t md,
                in ingress_intrinsic_metadata_t ig_intr_md,
                in ingress_intrinsic_metadata_from_parser_t prsr_md,
                inout ingress_intrinsic_metadata_for_deparser_t dprsr_md,
                inout ingress_intrinsic_metadata_for_tm_t tm_md) {
    action forward(bit<9> port, bit<8> ttl) {
        tm_md.ucast_egress_port = port;
        hdr.ipv4.ttl = ttl;
    }

    table routes {
        key = { hdr.ipv4.dst_addr : ternary; }
        actions = { forward; }
        size = 64;
    }

    apply {
        routes.apply();
        tm_md.bypass_egress = 1;
    }
}

control IngressDeparser(packet_out pkt, inout Headers hdr, in empty_metadata_t md,
                        in ingress_intrinsic_metadata_for_deparser_t dprsr_md) {
    Checksum() ip;
    Checksum() udp;

    apply {
        // IPv4 needs both bytes of the shared container. UDP needs only protocol.
        hdr.ipv4.hdr_checksum = ip.update({
            hdr.ipv4.version, hdr.ipv4.ihl, hdr.ipv4.diffserv, hdr.ipv4.total_len,
            hdr.ipv4.identification, hdr.ipv4.flags, hdr.ipv4.frag_offset,
            hdr.ipv4.ttl, hdr.ipv4.protocol, hdr.ipv4.src_addr, hdr.ipv4.dst_addr
        });
        hdr.udp.checksum = udp.update({
            hdr.ipv4.src_addr, hdr.ipv4.dst_addr, 8w0, hdr.ipv4.protocol,
            hdr.udp.hdr_length, hdr.udp.src_port, hdr.udp.dst_port
        });
        pkt.emit(hdr);
    }
}

Pipeline(IngressParser(), Ingress(), IngressDeparser(),
         EmptyEgressParser(), EmptyEgress(), EmptyEgressDeparser()) pipe;

Switch(pipe) main;
