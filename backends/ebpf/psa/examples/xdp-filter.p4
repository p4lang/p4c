/*
 * SPDX-FileCopyrightText: 2026 Ishan Raj Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * This P4 program follows the behavior of xdp-filter, a packet filter for XDP
 * (https://github.com/xdp-project/xdp-tools/tree/main/xdp-filter). A packet is compared with rules
 * on its Ethernet, IPv4 and IPv6 addresses and its TCP and UDP ports. By default, packets that
 * match a rule are dropped and all others go to the kernel stack. If FILT_MODE_DENY is defined,
 * packets that match a rule go to the kernel stack and all others are dropped. Malformed packets
 * that match no rule are always dropped.
 *
 * Unlike the original, this program does not look behind IPv6 extension headers, because the eBPF
 * back end cannot skip a header of variable length.
 */

#include <core.p4>
#include <psa.p4>

error {
    UnsupportedArp,
    InvalidIpv4HeaderLength,
    InvalidTcpHeaderLength,
    InvalidUdpLength
}

// Packets sent to this port go to the kernel stack.
const PortId_t PORT_KERNEL = (PortId_t) 0;
const bit<8> PROTO_TCP = 6;
const bit<8> PROTO_UDP = 17;
const bit<8> PROTO_ICMPV6 = 58;
const bit<16> ARP_REQUEST = 1;
const bit<16> ARP_REPLY = 2;
const bit<8> ND_SOLICITATION = 135;
const bit<8> ND_ADVERTISEMENT = 136;

// Indexes of the counters for the verdicts, equal to the return codes of XDP
const bit<32> VERDICT_ABORTED = 0;
const bit<32> VERDICT_DROP = 1;
const bit<32> VERDICT_PASS = 2;

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}

header vlan_tag_t {
    bit<16> tci;
    bit<16> ether_type;
}

header arp_t {
    bit<16> hw_type;
    bit<16> proto_type;
    bit<8>  hw_len;
    bit<8>  proto_len;
    bit<16> op;
    bit<48> sender_hw;
    bit<32> sender_ip;
    bit<48> target_hw;
    bit<32> target_ip;
}

header ipv4_t {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  tos;
    bit<16> len;
    bit<16> identification;
    bit<3>  flags;
    bit<13> frag_offset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> hdr_checksum;
    bit<32> src_addr;
    bit<32> dst_addr;
}

// The length of the options is a multiple of 4 bytes, up to 40 bytes. These headers add up to every
// possible length.
header ipv4_options_4_t {
    bit<32> data;
}

header ipv4_options_8_t {
    bit<32> data1;
    bit<32> data2;
}

header ipv4_options_16_t {
    bit<128> data;
}

header ipv4_options_32_t {
    bit<128> data1;
    bit<128> data2;
}

header ipv6_t {
    // Version, traffic class and flow label
    bit<32>  version_class_label;
    bit<16>  len;
    bit<8>   next_header;
    bit<8>   hop_limit;
    bit<128> src_addr;
    bit<128> dst_addr;
}

header icmpv6_t {
    bit<8>  type;
    bit<8>  code;
    bit<16> checksum;
    bit<32> data;
}

// A neighbor solicitation or advertisement
header nd_t {
    bit<8>   type;
    bit<8>   code;
    bit<16>  checksum;
    bit<32>  data;
    bit<128> target;
}

header tcp_t {
    bit<16> src_port;
    bit<16> dst_port;
    bit<32> seq_no;
    bit<32> ack_no;
    bit<4>  data_offset;
    bit<4>  res;
    bit<8>  flags;
    bit<16> window;
    bit<16> checksum;
    bit<16> urgent_ptr;
}

header udp_t {
    bit<16> src_port;
    bit<16> dst_port;
    bit<16> length;
    bit<16> checksum;
}

struct headers_t {
    ethernet_t        ethernet;
    vlan_tag_t        vlan1;
    vlan_tag_t        vlan2;
    vlan_tag_t        vlan3;
    vlan_tag_t        vlan4;
    ipv4_t            ipv4;
    ipv4_options_32_t ipv4_options_32;
    ipv4_options_16_t ipv4_options_16;
    ipv4_options_8_t  ipv4_options_8;
    ipv4_options_4_t  ipv4_options_4;
    ipv6_t            ipv6;
}

// The headers in the metadata are only read with lookahead. They stay in the packet, so the
// deparser does not have to write them again. This also keeps headers_t small enough for the XDP
// headroom, where the compiler stores it when a packet goes to the kernel stack. There is no space
// left: with a larger headers_t, XDP drops these packets in the "head" mode of xdp2tc.
struct metadata_t {
    arp_t    arp;
    nd_t     nd;
    bit<32>  ipv4_src;
    bit<32>  ipv4_dst;
    bit<128> ipv6_src;
    bit<128> ipv6_dst;
    // True if the IPv4, IPv6 or ARP header is complete, even if the headers behind it are not
    bool     has_addresses;
    bit<8>   protocol;
    // Offset of the TCP or UDP header in bytes
    bit<32>  l4_offset;
    bool     has_ports;
    bit<16>  src_port;
    bit<16>  dst_port;
    // Length of the IPv4 options in units of 4 bytes
    bit<8>   options_len;
}

struct empty_t {
}

parser ingress_parser(packet_in packet,
                      out headers_t hdr,
                      inout metadata_t meta,
                      in psa_ingress_parser_input_metadata_t istd,
                      in empty_t resubmit_meta,
                      in empty_t recirculate_meta) {
    state start {
        // PSA does not specify the initial values of the metadata.
        meta.arp.setInvalid();
        meta.nd.setInvalid();
        meta.has_addresses = false;
        meta.protocol = 0;
        meta.l4_offset = 14;
        meta.has_ports = false;
        meta.src_port = 0;
        meta.dst_port = 0;
        meta.options_len = 0;
        packet.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            0x8100: parse_vlan1;
            0x88a8: parse_vlan1;
            0x0800: parse_ipv4;
            0x0806: parse_arp;
            0x86dd: parse_ipv6;
            default: accept;
        }
    }

    state parse_vlan1 {
        packet.extract(hdr.vlan1);
        meta.l4_offset = meta.l4_offset + 4;
        transition select(hdr.vlan1.ether_type) {
            0x8100: parse_vlan2;
            0x88a8: parse_vlan2;
            0x0800: parse_ipv4;
            0x0806: parse_arp;
            0x86dd: parse_ipv6;
            default: accept;
        }
    }

    state parse_vlan2 {
        packet.extract(hdr.vlan2);
        meta.l4_offset = meta.l4_offset + 4;
        transition select(hdr.vlan2.ether_type) {
            0x8100: parse_vlan3;
            0x88a8: parse_vlan3;
            0x0800: parse_ipv4;
            0x0806: parse_arp;
            0x86dd: parse_ipv6;
            default: accept;
        }
    }

    state parse_vlan3 {
        packet.extract(hdr.vlan3);
        meta.l4_offset = meta.l4_offset + 4;
        transition select(hdr.vlan3.ether_type) {
            0x8100: parse_vlan4;
            0x88a8: parse_vlan4;
            0x0800: parse_ipv4;
            0x0806: parse_arp;
            0x86dd: parse_ipv6;
            default: accept;
        }
    }

    state parse_vlan4 {
        packet.extract(hdr.vlan4);
        meta.l4_offset = meta.l4_offset + 4;
        transition select(hdr.vlan4.ether_type) {
            0x0800: parse_ipv4;
            0x0806: parse_arp;
            0x86dd: parse_ipv6;
            default: accept;
        }
    }

    state parse_arp {
        meta.arp = packet.lookahead<arp_t>();
        verify(meta.arp.hw_type == 1 && meta.arp.proto_type == 0x0800 &&
               meta.arp.hw_len == 6 && meta.arp.proto_len == 4, error.UnsupportedArp);
        meta.has_addresses = true;
        transition accept;
    }

    state parse_ipv4 {
        packet.extract(hdr.ipv4);
        verify(hdr.ipv4.ihl >= 5, error.InvalidIpv4HeaderLength);
        meta.protocol = hdr.ipv4.protocol;
        meta.l4_offset = meta.l4_offset + ((bit<32>) hdr.ipv4.ihl << 2);
        meta.options_len = (bit<8>) hdr.ipv4.ihl - 5;
        transition select(meta.options_len) {
            0: parse_l4;
            8 &&& 8: parse_ipv4_options_32;
            4 &&& 4: parse_ipv4_options_16;
            2 &&& 2: parse_ipv4_options_8;
            default: parse_ipv4_options_4;
        }
    }

    state parse_ipv4_options_32 {
        packet.extract(hdr.ipv4_options_32);
        transition select(meta.options_len) {
            8: parse_l4;
            2 &&& 2: parse_ipv4_options_8;
            default: parse_ipv4_options_4;
        }
    }

    state parse_ipv4_options_16 {
        packet.extract(hdr.ipv4_options_16);
        transition select(meta.options_len) {
            4: parse_l4;
            2 &&& 2: parse_ipv4_options_8;
            default: parse_ipv4_options_4;
        }
    }

    state parse_ipv4_options_8 {
        packet.extract(hdr.ipv4_options_8);
        transition select(meta.options_len) {
            1 &&& 1: parse_ipv4_options_4;
            default: parse_l4;
        }
    }

    state parse_ipv4_options_4 {
        packet.extract(hdr.ipv4_options_4);
        transition parse_l4;
    }

    state parse_ipv6 {
        packet.extract(hdr.ipv6);
        meta.has_addresses = true;
        meta.protocol = hdr.ipv6.next_header;
        meta.l4_offset = meta.l4_offset + 40;
        transition select(hdr.ipv6.next_header) {
            PROTO_ICMPV6: parse_icmpv6;
            default: parse_l4;
        }
    }

    state parse_icmpv6 {
        icmpv6_t icmpv6 = packet.lookahead<icmpv6_t>();
        transition select(icmpv6.type) {
            ND_SOLICITATION: parse_nd;
            ND_ADVERTISEMENT: parse_nd;
            default: accept;
        }
    }

    state parse_nd {
        meta.nd = packet.lookahead<nd_t>();
        transition accept;
    }

    state parse_l4 {
        meta.has_addresses = true;
        transition select(meta.protocol) {
            PROTO_TCP: parse_tcp;
            PROTO_UDP: parse_udp;
            default: accept;
        }
    }

    state parse_tcp {
        tcp_t tcp = packet.lookahead<tcp_t>();
        verify(meta.l4_offset + ((bit<32>) tcp.data_offset << 2) <= packet.length(),
               error.InvalidTcpHeaderLength);
        meta.has_ports = true;
        meta.src_port = tcp.src_port;
        meta.dst_port = tcp.dst_port;
        transition accept;
    }

    state parse_udp {
        udp_t udp = packet.lookahead<udp_t>();
        verify(udp.length >= 8, error.InvalidUdpLength);
        meta.has_ports = true;
        meta.src_port = udp.src_port;
        meta.dst_port = udp.dst_port;
        transition accept;
    }
}

// A table with one rule per entry and a counter for every rule
#define FILTER_TABLE(NAME, KEYS, SIZE)                                       \
    DirectCounter<bit<64>>(PSA_CounterType_t.PACKETS) NAME##_hits;           \
    action NAME##_match() { NAME##_hits.count(); }                           \
    table NAME {                                                             \
        key = { KEYS }                                                       \
        actions = { NAME##_match; NoAction; }                                \
        const default_action = NoAction();                                   \
        psa_direct_counter = NAME##_hits;                                    \
        size = SIZE;                                                         \
    }

control ingress(inout headers_t hdr,
                inout metadata_t meta,
                in psa_ingress_input_metadata_t istd,
                inout psa_ingress_output_metadata_t ostd) {
    FILTER_TABLE(eth_dst, hdr.ethernet.dst_addr : exact;, 10000)
    FILTER_TABLE(eth_src, hdr.ethernet.src_addr : exact;, 10000)
    FILTER_TABLE(ipv4_dst, meta.ipv4_dst : exact;, 10000)
    FILTER_TABLE(ipv4_src, meta.ipv4_src : exact;, 10000)
    FILTER_TABLE(ipv6_dst, meta.ipv6_dst : exact;, 10000)
    FILTER_TABLE(ipv6_src, meta.ipv6_src : exact;, 10000)
    FILTER_TABLE(port_dst, meta.dst_port : exact; meta.protocol : exact;, 131072)
    FILTER_TABLE(port_src, meta.src_port : exact; meta.protocol : exact;, 131072)

    Counter<bit<64>, bit<32>>(3, PSA_CounterType_t.PACKETS_AND_BYTES) verdicts;

    apply {
        bool match = false;

        if (eth_dst.apply().hit) {
            match = true;
        } else if (eth_src.apply().hit) {
            match = true;
        }

        if (!match && meta.has_addresses) {
            if (hdr.ipv4.isValid()) {
                meta.ipv4_dst = hdr.ipv4.dst_addr;
                meta.ipv4_src = hdr.ipv4.src_addr;
                if (ipv4_dst.apply().hit) {
                    match = true;
                } else if (ipv4_src.apply().hit) {
                    match = true;
                }
            } else if (meta.arp.isValid()) {
                meta.ipv4_src = meta.arp.sender_ip;
                if (ipv4_src.apply().hit) {
                    match = true;
                } else if (meta.arp.op == ARP_REQUEST) {
                    // The sender wants to talk to the target.
                    meta.ipv4_dst = meta.arp.target_ip;
                    if (ipv4_dst.apply().hit) {
                        match = true;
                    }
                } else if (meta.arp.op == ARP_REPLY) {
                    // The target address belongs to a host that sends packets.
                    meta.ipv4_src = meta.arp.target_ip;
                    if (ipv4_src.apply().hit) {
                        match = true;
                    }
                }
            } else if (hdr.ipv6.isValid()) {
                meta.ipv6_dst = hdr.ipv6.dst_addr;
                meta.ipv6_src = hdr.ipv6.src_addr;
                if (ipv6_dst.apply().hit) {
                    match = true;
                } else if (ipv6_src.apply().hit) {
                    match = true;
                } else if (meta.nd.isValid()) {
                    if (meta.nd.type == ND_SOLICITATION) {
                        meta.ipv6_dst = meta.nd.target;
                        if (ipv6_dst.apply().hit) {
                            match = true;
                        }
                    } else {
                        meta.ipv6_src = meta.nd.target;
                        if (ipv6_src.apply().hit) {
                            match = true;
                        }
                    }
                }
            }
        }

        if (!match && meta.has_ports) {
            if (port_dst.apply().hit) {
                match = true;
            } else if (port_src.apply().hit) {
                match = true;
            }
        }

        // PSA drops the packet unless it is sent to a port.
        if (!match && istd.parser_error != error.NoError) {
            verdicts.count(VERDICT_ABORTED);
#ifdef FILT_MODE_DENY
        } else if (match) {
#else
        } else if (!match) {
#endif
            verdicts.count(VERDICT_PASS);
            send_to_port(ostd, PORT_KERNEL);
        } else {
            verdicts.count(VERDICT_DROP);
        }
    }
}

control ingress_deparser(packet_out packet,
                         out empty_t clone_i2e_meta,
                         out empty_t resubmit_meta,
                         out empty_t normal_meta,
                         inout headers_t hdr,
                         in metadata_t meta,
                         in psa_ingress_output_metadata_t istd) {
    apply {
        packet.emit(hdr.ethernet);
        packet.emit(hdr.vlan1);
        packet.emit(hdr.vlan2);
        packet.emit(hdr.vlan3);
        packet.emit(hdr.vlan4);
        packet.emit(hdr.ipv4);
        packet.emit(hdr.ipv4_options_32);
        packet.emit(hdr.ipv4_options_16);
        packet.emit(hdr.ipv4_options_8);
        packet.emit(hdr.ipv4_options_4);
        packet.emit(hdr.ipv6);
    }
}

parser egress_parser(packet_in packet,
                     out headers_t hdr,
                     inout metadata_t meta,
                     in psa_egress_parser_input_metadata_t istd,
                     in empty_t normal_meta,
                     in empty_t clone_i2e_meta,
                     in empty_t clone_e2e_meta) {
    state start {
        transition accept;
    }
}

control egress(inout headers_t hdr,
               inout metadata_t meta,
               in psa_egress_input_metadata_t istd,
               inout psa_egress_output_metadata_t ostd) {
    apply { }
}

control egress_deparser(packet_out packet,
                        out empty_t clone_e2e_meta,
                        out empty_t recirculate_meta,
                        inout headers_t hdr,
                        in metadata_t meta,
                        in psa_egress_output_metadata_t istd,
                        in psa_egress_deparser_input_metadata_t edstd) {
    apply { }
}

IngressPipeline(ingress_parser(), ingress(), ingress_deparser()) ip;
EgressPipeline(egress_parser(), egress(), egress_deparser()) ep;
PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
