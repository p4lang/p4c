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
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_1() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_2() {
        ostd.egress_port = 32w4;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_3() {
        ostd.egress_port = 32w5;
    }
    @name("cIngress.as") ActionSelector(PSA_HashAlgorithm_t.CRC16, 32w128, 32w16) as_0;
    @name("cIngress.set_port") action set_port(@name("port") bit<32> port) {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = port;
    }
    @name("cIngress.other") action other() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w9;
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
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_1();
        }
        const default_action = send_to_port_1();
    }
    @hidden table tbl_send_to_port_0 {
        actions = {
            send_to_port_2();
        }
        const default_action = send_to_port_2();
    }
    @hidden table tbl_send_to_port_1 {
        actions = {
            send_to_port_3();
        }
        const default_action = send_to_port_3();
    }
    apply {
        tbl_send_to_port.apply();
        switch (forwarding_0.apply().action_run) {
            NoAction_1: {
                tbl_send_to_port_0.apply();
            }
            default: {
                tbl_send_to_port_1.apply();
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
    @hidden action emptygroupaction104() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_emptygroupaction104 {
        actions = {
            emptygroupaction104();
        }
        const default_action = emptygroupaction104();
    }
    apply {
        tbl_emptygroupaction104.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action emptygroupaction116() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_emptygroupaction116 {
        actions = {
            emptygroupaction116();
        }
        const default_action = emptygroupaction116();
    }
    apply {
        tbl_emptygroupaction116.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
