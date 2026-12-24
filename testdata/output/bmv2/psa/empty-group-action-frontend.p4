#include <core.p4>
#include <bmv2/psa.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct empty_metadata_t {
}

struct metadata_t {
}

struct headers_t {
    ethernet_t ethernet;
}

parser IngressParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t user_meta, in psa_ingress_parser_input_metadata_t istd, in empty_metadata_t resubmit_meta, in empty_metadata_t recirculate_meta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control cIngress(inout headers_t hdr, inout metadata_t user_meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("cIngress.meta") psa_ingress_output_metadata_t meta_0;
    @name("cIngress.egress_port") PortId_t egress_port_0;
    @name("cIngress.meta") psa_ingress_output_metadata_t meta_6;
    @name("cIngress.egress_port") PortId_t egress_port_6;
    @name("cIngress.meta") psa_ingress_output_metadata_t meta_7;
    @name("cIngress.egress_port") PortId_t egress_port_7;
    @name("cIngress.meta") psa_ingress_output_metadata_t meta_8;
    @name("cIngress.egress_port") PortId_t egress_port_8;
    @name("cIngress.meta") psa_ingress_output_metadata_t meta_9;
    @name("cIngress.egress_port") PortId_t egress_port_9;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_1() {
        meta_7 = ostd;
        egress_port_7 = (PortId_t)32w1;
        meta_7.drop = false;
        meta_7.multicast_group = (MulticastGroup_t)32w0;
        meta_7.egress_port = egress_port_7;
        ostd = meta_7;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_2() {
        meta_8 = ostd;
        egress_port_8 = (PortId_t)32w4;
        meta_8.drop = false;
        meta_8.multicast_group = (MulticastGroup_t)32w0;
        meta_8.egress_port = egress_port_8;
        ostd = meta_8;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_3() {
        meta_9 = ostd;
        egress_port_9 = (PortId_t)32w5;
        meta_9.drop = false;
        meta_9.multicast_group = (MulticastGroup_t)32w0;
        meta_9.egress_port = egress_port_9;
        ostd = meta_9;
    }
    @name("cIngress.as") ActionSelector(PSA_HashAlgorithm_t.CRC16, 32w128, 32w16) as_0;
    @name("cIngress.set_port") action set_port(@name("port") PortId_t port) {
        meta_0 = ostd;
        egress_port_0 = port;
        meta_0.drop = false;
        meta_0.multicast_group = (MulticastGroup_t)32w0;
        meta_0.egress_port = egress_port_0;
        ostd = meta_0;
    }
    @name("cIngress.other") action other() {
        meta_6 = ostd;
        egress_port_6 = (PortId_t)32w9;
        meta_6.drop = false;
        meta_6.multicast_group = (MulticastGroup_t)32w0;
        meta_6.egress_port = egress_port_6;
        ostd = meta_6;
    }
    @name("cIngress.forwarding") table forwarding_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_port();
            other();
            NoAction_1();
        }
        psa_implementation = as_0;
        psa_empty_group_action = NoAction_1();
        default_action = other();
    }
    apply {
        send_to_port_1();
        switch (forwarding_0.apply().action_run) {
            NoAction_1: {
                send_to_port_2();
            }
            default: {
                send_to_port_3();
            }
        }
    }
}

parser EgressParserImpl(packet_in buffer, out headers_t hdr, inout metadata_t user_meta, in psa_egress_parser_input_metadata_t istd, in empty_metadata_t normal_meta, in empty_metadata_t clone_i2e_meta, in empty_metadata_t clone_e2e_meta) {
    state start {
        buffer.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control cEgress(inout headers_t hdr, inout metadata_t user_meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    apply {
    }
}

control IngressDeparserImpl(packet_out buffer, out empty_metadata_t clone_i2e_meta, out empty_metadata_t resubmit_meta, out empty_metadata_t normal_meta, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t istd) {
    apply {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    apply {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
