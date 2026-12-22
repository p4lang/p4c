/*
 * SPDX-FileCopyrightText: 2024 Davide Scano
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * This P4 program is a port of the forwarding path of Katran, an L4 load balancer written in C for XDP
 * (https://github.com/facebookincubator/katran). It includes the following functionality:
 * - selection of a server by the flow of the packet
 * - IPv4-in-IPv4 and IPv6-in-IPv6 encapsulation
 * - forwarding of packets that are already encapsulated
 */

#include <core.p4>
#include <psa.p4>

#define DEFAULT_TTL 64

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}
const bit<16> ETH_HEADER_LEN = 14;

header ipv6_t {
    bit<4>  version;
    bit<8>  traffic_class;
    bit<20> flow_label;
    bit<16> len;
    bit<8>  next_header;
    bit<8>  hop_limit;
    bit<128> src_addr;
    bit<128> dst_addr;
}
const bit<16> IPV6_MIN_HEAD_LEN = 40;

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
const bit<16> IPV4_MIN_HEAD_LEN = 20;

header icmp_t {
    bit<8>  type;
    bit<8>  code;
    bit<16> hdr_checksum;
}
const bit<16> ICMP_MIN_HEAD_LEN = 8;

header tcp_t {
    bit<16> src_port;
    bit<16> dst_port;
    bit<32> seq_no;
    bit<32> ack_no;
    bit<4>  data_offset;
    bit<3>  res;
    bit<3>  ecn;
    bit<6>  ctrl;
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
const bit<16> UDP_HEADER_LEN = 8;

const bit<8> PROTO_IPIP = 4;
const bit<8> PROTO_IPV6 = 41;

struct headers_t {
    ethernet_t ethernet;
    // Headers that the load balancer adds in front of the packet
    ipv4_t encap_ipv4;
    ipv6_t encap_ipv6;
    ipv4_t v_ipv4;
    ipv6_t v_ipv6;
    ipv4_t ipv4;
    ipv6_t ipv6;
    icmp_t icmp;
    tcp_t tcp;
    udp_t udp;
}

struct local_metadata_t {
       bool     isIPoIP;
       bool     noHit;
       bit<16>  l4_src_port;
       bit<16>  l4_dst_port;
}

struct empty_metadata_t {
}

parser parser_ingress(packet_in packet,
                      out headers_t hdr,
                      inout local_metadata_t local_metadata,
                      in psa_ingress_parser_input_metadata_t standard_metadata,
                      in empty_metadata_t resub_meta,
                      in empty_metadata_t recirc_meta) {

    state start {
        transition parse_ethernet;
    }

    state parse_ethernet {
        packet.extract(hdr.ethernet);
        transition select(hdr.ethernet.ether_type) {
            0x800:  parse_v_ipv4;
            0x86dd: parse_v_ipv6;
            default: accept;
        }
    }
    // Virtual IP address
    state parse_v_ipv4 {
        packet.extract(hdr.v_ipv4);
        transition select(hdr.v_ipv4.protocol) {
            0x01: parse_icmp;
            0x04: parse_ipv4;
            0x06: parse_tcp;
            0x11: parse_udp;
            default: accept;
        }
    }
    // Virtual IP address
    state parse_v_ipv6 {
        packet.extract(hdr.v_ipv6);
        transition select(hdr.v_ipv6.next_header) {
            0x29: parse_ipv6;
            0x06: parse_tcp;
            0x11: parse_udp;
            0x3a: parse_icmp;
            default: accept;
        }
    }
    // Service IP address
    state parse_ipv4 {
        packet.extract(hdr.ipv4);
        local_metadata.isIPoIP = true;
        transition select(hdr.ipv4.protocol) {
            0x01: parse_icmp;
            0x06: parse_tcp;
            0x11: parse_udp;
            default: accept;
        }
    }
    // Service IP address
    state parse_ipv6 {
        packet.extract(hdr.ipv6);
        local_metadata.isIPoIP = true;
        transition select(hdr.ipv6.next_header) {
            0x3a: parse_icmp;
            0x06: parse_tcp;
            0x11: parse_udp;
            default: accept;
        }
    }

    state parse_icmp {
        packet.extract(hdr.icmp);
        transition accept;
    }

    state parse_tcp {
        packet.extract(hdr.tcp);
        local_metadata.l4_src_port = hdr.tcp.src_port;
        local_metadata.l4_dst_port = hdr.tcp.dst_port;
        transition accept;
    }

    state parse_udp {
        packet.extract(hdr.udp);
        local_metadata.l4_src_port = hdr.udp.src_port;
        local_metadata.l4_dst_port = hdr.udp.dst_port;
        transition accept;
    }
}

parser parser_egress(packet_in packet,
                    out headers_t hdr,
                    inout local_metadata_t local_metadata,
                    in psa_egress_parser_input_metadata_t istd,
                    in empty_metadata_t normal_meta,
                    in empty_metadata_t clone_i2e_meta,
                    in empty_metadata_t clone_e2e_meta) {
    state start {
        transition accept;
    }
}

control table_ingress(inout headers_t hdr,
                          inout local_metadata_t local_metadata,
                          in psa_ingress_input_metadata_t standard_metadata,
                          inout psa_ingress_output_metadata_t ostd) {

    action forwarding(PortId_t port) {
        ostd.drop = false;
        ostd.egress_port = port;
        local_metadata.noHit = true;
    }

    table table_fwd {
        key = {
            hdr.v_ipv6.dst_addr  : ternary;
            hdr.v_ipv4.dst_addr  : ternary;
            hdr.v_ipv4.isValid() : exact;
            hdr.v_ipv6.isValid() : exact;
            local_metadata.isIPoIP : exact;
        }
        actions = {
            forwarding;
            NoAction;
        }
        const default_action = NoAction();
        size = 10;

    }

    apply {
        table_fwd.apply();
     }
}

control table_forward_encap(inout headers_t hdr,
                          inout local_metadata_t local_metadata,
                          in psa_ingress_input_metadata_t standard_metadata,
                          inout psa_ingress_output_metadata_t ostd) {

    ActionSelector(PSA_HashAlgorithm_t.CRC32, 128, 10) as1;
    ActionSelector(PSA_HashAlgorithm_t.CRC32, 128, 10) as2;

    // Like XDP_TX: the packet leaves on the port on which it arrived.
    action send_back() {
        ostd.drop = false;
        ostd.egress_port = (PortId_t) (PortIdUint_t) standard_metadata.ingress_port;
    }

    action forwarding_encap_v6(bit<128> ipv6_dst, bit<128> ipv6_src) {
        // The IPv6 fields are filled according to create_v6_hdr from encap_helpers.h
        hdr.encap_ipv6.setValid();
        hdr.encap_ipv6.version = 6;
        hdr.encap_ipv6.traffic_class = hdr.v_ipv6.traffic_class;
        hdr.encap_ipv6.flow_label = 0;
        hdr.encap_ipv6.len = hdr.v_ipv6.len + IPV6_MIN_HEAD_LEN;
        hdr.encap_ipv6.next_header = PROTO_IPV6;
        hdr.encap_ipv6.hop_limit = DEFAULT_TTL;
        hdr.encap_ipv6.dst_addr = ipv6_dst;
        hdr.encap_ipv6.src_addr = ipv6_src;
        send_back();
    }

    action forwarding_encap_v4(bit<32> ipv4_dst, bit<32> ipv4_src) {
        // The IPv4 fields are filled according to create_v4_hdr from encap_helpers.h
        hdr.encap_ipv4.setValid();
        hdr.encap_ipv4.version = 4;
        hdr.encap_ipv4.ihl = 5;
        hdr.encap_ipv4.tos = hdr.v_ipv4.tos;
        hdr.encap_ipv4.len = hdr.v_ipv4.len + IPV4_MIN_HEAD_LEN;
        hdr.encap_ipv4.identification = 0;
        hdr.encap_ipv4.flags = 0;
        hdr.encap_ipv4.frag_offset = 0;
        hdr.encap_ipv4.ttl = DEFAULT_TTL;
        hdr.encap_ipv4.protocol = PROTO_IPIP;
        hdr.encap_ipv4.dst_addr = ipv4_dst;
        hdr.encap_ipv4.src_addr = ipv4_src;
        send_back();
    }

    table table_fwd_encap_v4 {
        key = {
           hdr.v_ipv4.isValid():        exact;
           // The flow. The TOS must not be part of it, or a flow can change its server.
           hdr.v_ipv4.dst_addr:         selector;
           hdr.v_ipv4.src_addr:         selector;
           hdr.v_ipv4.protocol:         selector;
           local_metadata.l4_src_port:  selector;
           local_metadata.l4_dst_port:  selector;
        }
        actions = {
            forwarding_encap_v4;
            NoAction;
        }
        psa_implementation = as1;
        const default_action = NoAction();
        size = 10;

    }

    table table_fwd_encap_v6 {
        key = {
           hdr.v_ipv6.isValid():        exact;
           // The flow. The TOS must not be part of it, or a flow can change its server.
           hdr.v_ipv6.dst_addr:         selector;
           hdr.v_ipv6.src_addr:         selector;
           hdr.v_ipv6.next_header:      selector;
           local_metadata.l4_src_port:  selector;
           local_metadata.l4_dst_port:  selector;
        }
        actions = {
            forwarding_encap_v6;
            NoAction;
        }
        psa_implementation = as2;
        const default_action = NoAction();
        size = 10;
    }

    apply {
        table_fwd_encap_v4.apply();
        table_fwd_encap_v6.apply();
     }
}

control deparser(packet_out packet,
                  out empty_metadata_t clone_i2e_meta,
                  out empty_metadata_t resubmit_meta,
                  out empty_metadata_t normal_meta,
                  inout headers_t hdr,
                  in local_metadata_t local_metadata,
                  in psa_ingress_output_metadata_t istd) {

    InternetChecksum() ck;

    apply {

        if (hdr.encap_ipv4.isValid()) {
            ck.clear();
            ck.add({ hdr.encap_ipv4.version, hdr.encap_ipv4.ihl, hdr.encap_ipv4.tos,
                     hdr.encap_ipv4.len,
                     hdr.encap_ipv4.identification,
                     hdr.encap_ipv4.flags, hdr.encap_ipv4.frag_offset,
                     hdr.encap_ipv4.ttl, hdr.encap_ipv4.protocol,
                     hdr.encap_ipv4.src_addr,
                     hdr.encap_ipv4.dst_addr });
            hdr.encap_ipv4.hdr_checksum = ck.get();
        }

        packet.emit(hdr.ethernet);
        packet.emit(hdr.encap_ipv4);
        packet.emit(hdr.encap_ipv6);
        packet.emit(hdr.v_ipv4);
        packet.emit(hdr.v_ipv6);
        packet.emit(hdr.ipv4);
        packet.emit(hdr.ipv6);
        packet.emit(hdr.icmp);
        packet.emit(hdr.tcp);
        packet.emit(hdr.udp);
    }
}

control deparser_egress(packet_out packet,
                        out empty_metadata_t clone_e2e_meta,
                        out empty_metadata_t recirculate_meta,
                        inout headers_t hdr,
                        in local_metadata_t local_metadata,
                        in psa_egress_output_metadata_t istd,
                        in psa_egress_deparser_input_metadata_t edstd) {
    apply {
    }
}

control ingress(inout headers_t hdr, inout local_metadata_t local_metadata, in psa_ingress_input_metadata_t standard_metadata,
                inout psa_ingress_output_metadata_t ostd) {

        apply {

        //For an incoming packet toward a VIP - katran is checking if it saw packet from the same
        //session before, and if it has - it sends the packet to the same real
        //(actual server/l7 lb which then processes/terminates the TCP session).
        table_ingress.apply(hdr,local_metadata, standard_metadata,ostd);

        //Outer packet destination not matched
        if(!local_metadata.noHit){
        //If it's a new session - from 5 tuples in the packet, calculate a hash value.
             table_forward_encap.apply(hdr,local_metadata, standard_metadata,ostd);
          }
        //TODO calculate new checksum
        }
}

control egress(inout headers_t hdr, inout local_metadata_t local_metadata, in psa_egress_input_metadata_t istd,
               inout psa_egress_output_metadata_t ostd) {
        apply {}
}

IngressPipeline(parser_ingress(),
                ingress(),
                deparser()) IngressP;

EgressPipeline(parser_egress(),
               egress(),
               deparser_egress()) EgressP;

PSA_Switch(IngressP,
           PacketReplicationEngine(),
           EgressP,
           BufferingQueueingEngine()) main;
