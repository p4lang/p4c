// SPDX-FileCopyrightText: 2026 Bheemraj J K
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <t2na.p4>

#include "../common/headers.p4"
#include "../common/util.p4"

// A 24-byte shim puts the IPv4 destination beyond the parser's 32-byte
// input window on one path, delaying the select on all paths into parse_ipv4.
header shim_h {
    bit<48> reserved;
    ether_type_t ether_type;
    bit<128> data;
}

struct headers_t {
    ethernet_h ethernet;
    shim_h shim;
    vlan_tag_h vlan_tag;
    ipv4_h ipv4;
    udp_h udp;
}

parser IngressParser(packet_in pkt, out headers_t hdr, out empty_metadata_t md,
                     out ingress_intrinsic_metadata_t ig_intr_md) {
    state start {
        pkt.extract(ig_intr_md);
        pkt.advance(PORT_METADATA_SIZE);
        transition parse_ethernet;
    }

    state parse_ethernet {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            0x88b5: parse_shim;
            ETHERTYPE_VLAN: parse_vlan;
            ETHERTYPE_IPV4: parse_ipv4;
            default: accept;
        }
    }

    state parse_shim {
        pkt.extract(hdr.shim);
        transition select(hdr.shim.ether_type) {
            ETHERTYPE_VLAN: parse_vlan;
            ETHERTYPE_IPV4: parse_ipv4;
            default: accept;
        }
    }

    state parse_vlan {
        pkt.extract(hdr.vlan_tag);
        transition select(hdr.vlan_tag.ether_type) {
            ETHERTYPE_IPV4: parse_ipv4;
            default: accept;
        }
    }

    // The MAC prefix must survive the scratch save of the IPv4 protocol.
    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        transition select(hdr.ipv4.dst_addr[31:28]) {
            4w0xe: check_mac;
            default: check_ttl;
        }
    }

    state check_mac {
        transition select(hdr.ethernet.dst_addr[47:40], hdr.ethernet.dst_addr[39:32]) {
            (8w0x01, 8w0x00): check_third_byte;
            default: accept;
        }
    }

    state check_third_byte {
        transition select(hdr.ethernet.dst_addr[31:24]) {
            8w0x5e: check_multicast_ttl;
            default: accept;
        }
    }

    state check_multicast_ttl {
        transition select(hdr.ipv4.ttl) {
            0: accept;
            1: accept;
            default: check_protocol;
        }
    }

    state check_ttl {
        transition select(hdr.ipv4.ttl) {
            0: accept;
            default: check_protocol;
        }
    }

    state check_protocol {
        transition select(hdr.ipv4.protocol) {
            IP_PROTOCOLS_UDP: parse_udp;
            default: accept;
        }
    }

    state parse_udp {
        pkt.extract(hdr.udp);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout empty_metadata_t md,
                in ingress_intrinsic_metadata_t ig_intr_md,
                in ingress_intrinsic_metadata_from_parser_t ig_prsr_md,
                inout ingress_intrinsic_metadata_for_deparser_t ig_dprsr_md,
                inout ingress_intrinsic_metadata_for_tm_t ig_tm_md) {
    apply {
        ig_tm_md.ucast_egress_port = 9;
        ig_tm_md.bypass_egress = 1;
        if (!hdr.udp.isValid()) {
            ig_dprsr_md.drop_ctl = 1;
        }
    }
}

control IngressDeparser(packet_out pkt, inout headers_t hdr, in empty_metadata_t md,
                        in ingress_intrinsic_metadata_for_deparser_t ig_dprsr_md) {
    apply {
        pkt.emit(hdr);
    }
}

Pipeline(IngressParser(), Ingress(), IngressDeparser(),
         EmptyEgressParser(), EmptyEgress(), EmptyEgressDeparser()) pipe;
Switch(pipe) main;
