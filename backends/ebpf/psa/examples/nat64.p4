/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * This P4 program is a port of the NAT64 translator from xdp-project/bpf-examples
 * (https://github.com/xdp-project/bpf-examples/tree/main/nat64-bpf), written in C for TC.
 * It covers static translation:
 * - IPv6 packets to the NAT64 prefix (e.g. 64:ff9b::/96) are translated to IPv4 if their
 *   source is allowed and has an IPv4 mapping, and dropped otherwise
 * - IPv4 packets to the IPv4 pool are translated back to IPv6 if the destination has a
 *   mapping, and dropped otherwise
 * - TCP, UDP and ICMP echo; the checksums are updated incrementally, as in the C version
 * - other IP packets are routed by the forwarding tables
 *
 * Differences from the C version:
 * - The C version creates the mappings in the data plane and expires them; here the control
 *   plane installs them.
 * - Other protocols and ICMP errors to the NAT64 prefix or the IPv4 pool are dropped; the C
 *   version translates them too.
 * - The C version hands translated IPv4 packets back to the kernel with
 *   bpf_redirect(BPF_F_INGRESS) and sends IPv6 packets out with bpf_redirect_neigh(); here
 *   forwarding tables select the port and the MAC addresses. The program therefore does the
 *   router's part too: it drops malformed and expired packets and decrements the TTL or hop
 *   limit once. It does not send ICMP errors.
 * - The C version translates UDP packets with a zero checksum and leaves the checksum zero, which
 *   is not valid in IPv6; here they are dropped.
 * - The C version changes the protocol of the packet with bpf_skb_change_proto(). The PSA-eBPF
 *   deparser resizes the packet with bpf_skb_adjust_room(), which leaves skb->protocol and the
 *   GSO type unchanged; the tests pass because the receiving veth parses the frame again.
 */

#include <core.p4>
#include <psa.p4>

typedef bit<48> mac_addr_t;
typedef bit<32> ipv4_addr_t;
typedef bit<96> ipv6_prefix_t;

const bit<16> ETHERTYPE_IPV4 = 0x0800;
const bit<16> ETHERTYPE_IPV6 = 0x86dd;

const bit<8> PROTO_ICMP   = 1;
const bit<8> PROTO_TCP    = 6;
const bit<8> PROTO_UDP    = 17;
const bit<8> PROTO_ICMPV6 = 58;

const bit<8> ICMP_ECHO_REPLY     = 0;
const bit<8> ICMP_ECHO_REQUEST   = 8;
const bit<8> ICMPV6_ECHO_REQUEST = 128;
const bit<8> ICMPV6_ECHO_REPLY   = 129;

const bit<8> NOT_TRANSLATED = 0;
const bit<8> TRANSLATED_6TO4 = 1;
const bit<8> TRANSLATED_4TO6 = 2;

/* RFC 7915, section 5.1: IPv4 packets of up to 1260 bytes are sent without DF. */
const bit<16> MAX_LEN_WITHOUT_DF = 1260;

const bit<32> ETH_HDR_LEN  = 14;
const bit<16> IPV4_HDR_LEN = 20;
const bit<32> IPV6_HDR_LEN = 40;
const bit<16> TCP_HDR_LEN  = 20;
const bit<16> UDP_HDR_LEN  = 8;
const bit<16> ICMP_ECHO_HDR_LEN = 8;
/* The longest IPv6 payload that fits in an IPv4 packet: 65535 - 20. */
const bit<16> MAX_L4_LEN = 65515;

header ethernet_t {
    mac_addr_t dst_addr;
    mac_addr_t src_addr;
    bit<16>    ether_type;
}

header ipv4_t {
    bit<4>      version;
    bit<4>      ihl;
    bit<8>      tos;
    bit<16>     total_len;
    bit<16>     identification;
    bit<3>      flags;
    bit<13>     frag_offset;
    bit<8>      ttl;
    bit<8>      protocol;
    bit<16>     hdr_checksum;
    ipv4_addr_t src_addr;
    ipv4_addr_t dst_addr;
}

header ipv6_t {
    bit<4>      version;
    bit<8>      traffic_class;
    bit<20>     flow_label;
    bit<16>     payload_len;
    bit<8>      next_hdr;
    bit<8>      hop_limit;
    /*
     * The eBPF backends reject computations on bit<128> values, such as concatenations, so each
     * address is split into its first 96 bits and the IPv4-sized last 32 bits. LPM tables on
     * IPv6 addresses therefore match on the first 96 bits only.
     */
    ipv6_prefix_t src_hi;
    ipv4_addr_t   src_lo;
    ipv6_prefix_t dst_hi;
    ipv4_addr_t   dst_lo;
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
    bit<16> len;
    bit<16> checksum;
}

/*
 * ICMP and ICMPv6 share the type, code and checksum; for echo messages the rest is the id and
 * sequence number.
 */
header icmp_t {
    bit<8>  type;
    bit<8>  code;
    bit<16> checksum;
    bit<32> rest;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t     ipv4;
    ipv6_t     ipv6;
    tcp_t      tcp;
    udp_t      udp;
    icmp_t     icmp;
}

struct metadata_t {
    bit<32>     pkt_len;
    bit<8>      translated;
    ipv6_prefix_t v6_prefix;
    /* The addresses before translation, for the incremental checksum updates. */
    ipv6_prefix_t old_src_hi;
    ipv4_addr_t   old_src_lo;
    ipv6_prefix_t old_dst_hi;
    ipv4_addr_t   old_dst_lo;
    ipv4_addr_t   old_src4;
    ipv4_addr_t   old_dst4;
    bit<16>       l4_len;
    bit<8>        old_icmp_type;
    bit<8>        old_ttl;
}

struct empty_metadata_t {
}

error {
    BadIpv4Checksum
}

parser IngressParserImpl(packet_in pkt,
                         out headers_t hdr,
                         inout metadata_t meta,
                         in psa_ingress_parser_input_metadata_t istd,
                         in empty_metadata_t resubmit_meta,
                         in empty_metadata_t recirculate_meta) {
    InternetChecksum() ck;

    state start {
        meta.pkt_len = pkt.length();
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            ETHERTYPE_IPV4: parse_ipv4;
            ETHERTYPE_IPV6: parse_ipv6;
            default: accept;
        }
    }

    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        /* The options are not parsed, so the checksum is only verified without them. */
        transition select(hdr.ipv4.ihl) {
            5: verify_ipv4;
            default: accept;
        }
    }

    state verify_ipv4 {
        ck.clear();
        ck.add({ hdr.ipv4.version, hdr.ipv4.ihl, hdr.ipv4.tos,
                 hdr.ipv4.total_len,
                 hdr.ipv4.identification,
                 hdr.ipv4.flags, hdr.ipv4.frag_offset,
                 hdr.ipv4.ttl, hdr.ipv4.protocol,
                 hdr.ipv4.hdr_checksum,
                 hdr.ipv4.src_addr,
                 hdr.ipv4.dst_addr });
        verify(ck.get() == 0, error.BadIpv4Checksum);
        /*
         * Fragments and packets with the reserved flag have no parsed L4 header, so they are not
         * translated, as in the C version. DF is ignored.
         */
        transition select(hdr.ipv4.flags, hdr.ipv4.frag_offset, hdr.ipv4.protocol) {
            (0 &&& 0b101, 0, PROTO_TCP): parse_tcp;
            (0 &&& 0b101, 0, PROTO_UDP): parse_udp;
            (0 &&& 0b101, 0, PROTO_ICMP): parse_icmp;
            default: accept;
        }
    }

    state parse_ipv6 {
        pkt.extract(hdr.ipv6);
        transition select(hdr.ipv6.next_hdr) {
            PROTO_TCP: parse_tcp;
            PROTO_UDP: parse_udp;
            PROTO_ICMPV6: parse_icmp;
            default: accept;
        }
    }

    state parse_tcp {
        pkt.extract(hdr.tcp);
        transition accept;
    }

    state parse_udp {
        pkt.extract(hdr.udp);
        transition accept;
    }

    state parse_icmp {
        pkt.extract(hdr.icmp);
        transition accept;
    }
}

control ingress(inout headers_t hdr,
                inout metadata_t meta,
                in psa_ingress_input_metadata_t istd,
                inout psa_ingress_output_metadata_t ostd) {
    Random<bit<16>>(0, 0xffff) ipv4_id;

    action drop() {
        ingress_drop(ostd);
    }

    action forward(PortId_t port, mac_addr_t src_mac, mac_addr_t dst_mac) {
        send_to_port(ostd, port);
        hdr.ethernet.src_addr = src_mac;
        hdr.ethernet.dst_addr = dst_mac;
    }

    action allow() {
    }

    action set_v6_prefix(ipv6_prefix_t prefix) {
        meta.v6_prefix = prefix;
    }

    action translate_6to4(ipv4_addr_t src_addr) {
        meta.translated = TRANSLATED_6TO4;
        meta.old_src_hi = hdr.ipv6.src_hi;
        meta.old_src_lo = hdr.ipv6.src_lo;
        meta.old_dst_hi = hdr.ipv6.dst_hi;
        meta.old_dst_lo = hdr.ipv6.dst_lo;

        hdr.ipv4.setValid();
        hdr.ipv4.version = 4;
        hdr.ipv4.ihl = 5;
        hdr.ipv4.tos = hdr.ipv6.traffic_class;
        hdr.ipv4.total_len = meta.l4_len + IPV4_HDR_LEN;
        hdr.ipv4.identification = 0;
        hdr.ipv4.flags = 0b010;  // DF
        hdr.ipv4.frag_offset = 0;
        hdr.ipv4.ttl = hdr.ipv6.hop_limit;
        hdr.ipv4.protocol = hdr.ipv6.next_hdr;
        hdr.ipv4.hdr_checksum = 0;
        hdr.ipv4.src_addr = src_addr;
        hdr.ipv4.dst_addr = hdr.ipv6.dst_lo;

        hdr.ipv6.setInvalid();
        hdr.ethernet.ether_type = ETHERTYPE_IPV4;
    }

    action translate_4to6(ipv6_prefix_t dst_hi, ipv4_addr_t dst_lo) {
        meta.translated = TRANSLATED_4TO6;
        meta.old_src4 = hdr.ipv4.src_addr;
        meta.old_dst4 = hdr.ipv4.dst_addr;

        hdr.ipv6.setValid();
        hdr.ipv6.version = 6;
        hdr.ipv6.traffic_class = hdr.ipv4.tos;
        hdr.ipv6.flow_label = 0;
        hdr.ipv6.payload_len = meta.l4_len;
        hdr.ipv6.next_hdr = hdr.ipv4.protocol;
        hdr.ipv6.hop_limit = hdr.ipv4.ttl;
        hdr.ipv6.src_hi = meta.v6_prefix;
        hdr.ipv6.src_lo = hdr.ipv4.src_addr;
        hdr.ipv6.dst_hi = dst_hi;
        hdr.ipv6.dst_lo = dst_lo;

        hdr.ipv4.setInvalid();
        hdr.ethernet.ether_type = ETHERTYPE_IPV6;
    }

    /* The NAT64 prefix; only /96 prefixes are supported, the IPv4 address is the last 32 bits. */
    table nat64_v6_prefix {
        key = {
            hdr.ipv6.dst_hi : exact;
        }
        actions = {
            allow;
            @defaultonly NoAction;
        }
        const default_action = NoAction();
        size = 4;
    }

    /* IPv6 sources that may use the translator (allowed_v6_src in the C version). */
    table nat64_allowed_src {
        key = {
            hdr.ipv6.src_hi : lpm;
        }
        actions = {
            allow;
            @defaultonly NoAction;
        }
        const default_action = NoAction();
        size = 64;
    }

    /* Static IPv6 to IPv4 source mappings (v6_state_map in the C version). */
    table nat64_v6_to_v4 {
        key = {
            hdr.ipv6.src_hi : exact;
            hdr.ipv6.src_lo : exact;
        }
        actions = {
            translate_6to4;
            @defaultonly NoAction;
        }
        const default_action = NoAction();
        size = 1024;
    }

    /*
     * The IPv4 pool that IPv6 sources are mapped into, and the NAT64 prefix for its traffic,
     * which should also be an entry of nat64_v6_prefix.
     */
    table nat64_v4_pool {
        key = {
            hdr.ipv4.dst_addr : lpm;
        }
        actions = {
            set_v6_prefix;
            @defaultonly NoAction;
        }
        const default_action = NoAction();
        size = 4;
    }

    /* IPv4 pool addresses back to IPv6 (v4_reversemap in the C version). */
    table nat64_v4_to_v6 {
        key = {
            hdr.ipv4.dst_addr : exact;
        }
        actions = {
            translate_4to6;
            @defaultonly NoAction;
        }
        const default_action = NoAction();
        size = 1024;
    }

    table ipv4_forward {
        key = {
            hdr.ipv4.dst_addr : lpm;
        }
        actions = {
            forward;
            drop;
        }
        default_action = drop();
        size = 64;
    }

    table ipv6_forward {
        key = {
            hdr.ipv6.dst_hi : lpm;
        }
        actions = {
            forward;
            drop;
        }
        default_action = drop();
        size = 64;
    }

    apply {
        meta.translated = NOT_TRANSLATED;
        bool to_nat64 = false;

        /*
         * Drop what a router drops: truncated packets, malformed headers and expired packets. The
         * packet can be longer than its IP length, because short Ethernet frames are padded.
         */
        if (istd.parser_error != error.NoError) {
            drop();
            return;
        }
        if (hdr.ipv4.isValid()) {
            bit<16> hdr_len = (bit<16>)hdr.ipv4.ihl << 2;
            if (hdr.ipv4.version != 4 || hdr_len < IPV4_HDR_LEN || hdr.ipv4.total_len < hdr_len ||
                ETH_HDR_LEN + (bit<32>)hdr.ipv4.total_len > meta.pkt_len || hdr.ipv4.ttl <= 1) {
                drop();
                return;
            }
            meta.old_ttl = hdr.ipv4.ttl;
            hdr.ipv4.ttl = hdr.ipv4.ttl - 1;
            /* Only used without IP options. */
            meta.l4_len = hdr.ipv4.total_len - IPV4_HDR_LEN;
        } else if (hdr.ipv6.isValid()) {
            if (hdr.ipv6.version != 6 || hdr.ipv6.hop_limit <= 1 ||
                ETH_HDR_LEN + IPV6_HDR_LEN + (bit<32>)hdr.ipv6.payload_len > meta.pkt_len) {
                drop();
                return;
            }
            hdr.ipv6.hop_limit = hdr.ipv6.hop_limit - 1;
            meta.l4_len = hdr.ipv6.payload_len;
        }

        /*
         * Only L4 headers that fit in the IP payload are translated. IPv6 needs a UDP checksum, and
         * a translator cannot compute a missing one from the headers alone.
         */
        bool l4_ok = false;
        if (hdr.tcp.isValid()) {
            bit<16> tcp_len = (bit<16>)hdr.tcp.data_offset << 2;
            l4_ok = tcp_len >= TCP_HDR_LEN && tcp_len <= meta.l4_len;
        } else if (hdr.udp.isValid()) {
            l4_ok = hdr.udp.len >= UDP_HDR_LEN && hdr.udp.len <= meta.l4_len &&
                    hdr.udp.checksum != 0;
        } else if (hdr.icmp.isValid()) {
            bool echo = false;
            if (hdr.ipv6.isValid()) {
                echo = hdr.icmp.type == ICMPV6_ECHO_REQUEST || hdr.icmp.type == ICMPV6_ECHO_REPLY;
            } else {
                echo = hdr.icmp.type == ICMP_ECHO_REQUEST || hdr.icmp.type == ICMP_ECHO_REPLY;
            }
            l4_ok = echo && meta.l4_len >= ICMP_ECHO_HDR_LEN;
        }

        if (hdr.ipv6.isValid()) {
            if (nat64_v6_prefix.apply().hit) {
                to_nat64 = true;
                ipv4_addr_t dst4 = hdr.ipv6.dst_lo;
                /* 0.0.0.0, 127.0.0.0/8 and multicast are not translated. */
                bool bad_dst = dst4 == 0 || dst4[31:24] == 127 || dst4[31:28] == 0xe;
                if (l4_ok && meta.l4_len <= MAX_L4_LEN && !bad_dst) {
                    if (nat64_allowed_src.apply().hit) {
                        nat64_v6_to_v4.apply();
                    }
                }
            }
        } else if (hdr.ipv4.isValid()) {
            if (nat64_v4_pool.apply().hit) {
                to_nat64 = true;
                if (l4_ok) {
                    nat64_v4_to_v6.apply();
                }
            }
        }

        if (meta.translated == TRANSLATED_6TO4) {
            if (hdr.ipv4.total_len <= MAX_LEN_WITHOUT_DF) {
                hdr.ipv4.flags = 0;
                hdr.ipv4.identification = ipv4_id.read();
            }
            if (hdr.icmp.isValid()) {
                meta.old_icmp_type = hdr.icmp.type;
                if (hdr.icmp.type == ICMPV6_ECHO_REQUEST) {
                    hdr.icmp.type = ICMP_ECHO_REQUEST;
                } else {
                    hdr.icmp.type = ICMP_ECHO_REPLY;
                }
                hdr.ipv4.protocol = PROTO_ICMP;
            }
        } else if (meta.translated == TRANSLATED_4TO6) {
            if (hdr.icmp.isValid()) {
                meta.old_icmp_type = hdr.icmp.type;
                if (hdr.icmp.type == ICMP_ECHO_REQUEST) {
                    hdr.icmp.type = ICMPV6_ECHO_REQUEST;
                } else {
                    hdr.icmp.type = ICMPV6_ECHO_REPLY;
                }
                hdr.ipv6.next_hdr = PROTO_ICMPV6;
            }
        }

        if (to_nat64 && meta.translated == NOT_TRANSLATED) {
            /* Traffic to the NAT64 prefix or the IPv4 pool that cannot be translated. */
            drop();
        } else if (hdr.ipv4.isValid()) {
            ipv4_forward.apply();
        } else if (hdr.ipv6.isValid()) {
            ipv6_forward.apply();
        }
    }
}

control IngressDeparserImpl(packet_out pkt,
                            out empty_metadata_t clone_i2e_meta,
                            out empty_metadata_t resubmit_meta,
                            out empty_metadata_t normal_meta,
                            inout headers_t hdr,
                            in metadata_t meta,
                            in psa_ingress_output_metadata_t istd) {
    InternetChecksum() ck;

    apply {
        if (meta.translated == TRANSLATED_6TO4) {
            ck.clear();
            ck.add({ hdr.ipv4.version, hdr.ipv4.ihl, hdr.ipv4.tos,
                     hdr.ipv4.total_len,
                     hdr.ipv4.identification,
                     hdr.ipv4.flags, hdr.ipv4.frag_offset,
                     hdr.ipv4.ttl, hdr.ipv4.protocol,
                     hdr.ipv4.src_addr,
                     hdr.ipv4.dst_addr });
            hdr.ipv4.hdr_checksum = ck.get();

            /*
             * The TCP and UDP pseudo headers of IPv4 and IPv6 have the same sum apart from the
             * addresses. ICMPv6 has a pseudo header and ICMP has none.
             */
            if (hdr.tcp.isValid()) {
                ck.clear();
                ck.subtract(hdr.tcp.checksum);
                ck.subtract({ meta.old_src_hi, meta.old_src_lo, meta.old_dst_hi, meta.old_dst_lo });
                ck.add({ hdr.ipv4.src_addr, hdr.ipv4.dst_addr });
                hdr.tcp.checksum = ck.get();
            } else if (hdr.udp.isValid()) {
                ck.clear();
                ck.subtract(hdr.udp.checksum);
                ck.subtract({ meta.old_src_hi, meta.old_src_lo, meta.old_dst_hi, meta.old_dst_lo });
                ck.add({ hdr.ipv4.src_addr, hdr.ipv4.dst_addr });
                hdr.udp.checksum = ck.get();
                if (hdr.udp.checksum == 0) {
                    hdr.udp.checksum = 0xffff;
                }
            } else if (hdr.icmp.isValid()) {
                ck.clear();
                ck.subtract(hdr.icmp.checksum);
                ck.subtract({ meta.old_src_hi, meta.old_src_lo, meta.old_dst_hi, meta.old_dst_lo,
                               meta.l4_len, 8w0, PROTO_ICMPV6 });
                ck.subtract({ meta.old_icmp_type, hdr.icmp.code });
                ck.add({ hdr.icmp.type, hdr.icmp.code });
                hdr.icmp.checksum = ck.get();
            }
        } else if (meta.translated == TRANSLATED_4TO6) {
            if (hdr.tcp.isValid()) {
                ck.clear();
                ck.subtract(hdr.tcp.checksum);
                ck.subtract({ meta.old_src4, meta.old_dst4 });
                ck.add({ hdr.ipv6.src_hi, hdr.ipv6.src_lo, hdr.ipv6.dst_hi, hdr.ipv6.dst_lo });
                hdr.tcp.checksum = ck.get();
            } else if (hdr.udp.isValid()) {
                ck.clear();
                ck.subtract(hdr.udp.checksum);
                ck.subtract({ meta.old_src4, meta.old_dst4 });
                ck.add({ hdr.ipv6.src_hi, hdr.ipv6.src_lo, hdr.ipv6.dst_hi, hdr.ipv6.dst_lo });
                hdr.udp.checksum = ck.get();
                if (hdr.udp.checksum == 0) {
                    hdr.udp.checksum = 0xffff;
                }
            } else if (hdr.icmp.isValid()) {
                ck.clear();
                ck.subtract(hdr.icmp.checksum);
                ck.subtract({ meta.old_icmp_type, hdr.icmp.code });
                ck.add({ hdr.icmp.type, hdr.icmp.code });
                ck.add({ hdr.ipv6.src_hi, hdr.ipv6.src_lo, hdr.ipv6.dst_hi, hdr.ipv6.dst_lo,
                          meta.l4_len, 8w0, PROTO_ICMPV6 });
                hdr.icmp.checksum = ck.get();
            }
        } else if (hdr.ipv4.isValid()) {
            /* Forwarded without translation: only the TTL has changed. */
            ck.clear();
            ck.subtract(hdr.ipv4.hdr_checksum);
            ck.subtract({ meta.old_ttl, hdr.ipv4.protocol });
            ck.add({ hdr.ipv4.ttl, hdr.ipv4.protocol });
            hdr.ipv4.hdr_checksum = ck.get();
        }

        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.ipv4);
        pkt.emit(hdr.ipv6);
        pkt.emit(hdr.tcp);
        pkt.emit(hdr.udp);
        pkt.emit(hdr.icmp);
    }
}

parser EgressParserImpl(packet_in pkt,
                        out headers_t hdr,
                        inout metadata_t meta,
                        in psa_egress_parser_input_metadata_t istd,
                        in empty_metadata_t normal_meta,
                        in empty_metadata_t clone_i2e_meta,
                        in empty_metadata_t clone_e2e_meta) {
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

control EgressDeparserImpl(packet_out pkt,
                           out empty_metadata_t clone_e2e_meta,
                           out empty_metadata_t recirculate_meta,
                           inout headers_t hdr,
                           in metadata_t meta,
                           in psa_egress_output_metadata_t istd,
                           in psa_egress_deparser_input_metadata_t edstd) {
    apply { }
}

IngressPipeline(IngressParserImpl(),
                ingress(),
                IngressDeparserImpl()) ip;

EgressPipeline(EgressParserImpl(),
               egress(),
               EgressDeparserImpl()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
