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
    @name("cIngress.color") PSA_MeterColor_t color_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @name("cIngress.dmeter") DirectMeter(PSA_MeterType_t.PACKETS) dmeter_0;
    @name("cIngress.color_it") action color_it() {
        color_0 = dmeter_0.execute();
        if (color_0 == PSA_MeterColor_t.GREEN) {
            hdr.ethernet.etherType = 16w1;
        } else if (color_0 == PSA_MeterColor_t.YELLOW) {
            hdr.ethernet.etherType = 16w2;
        } else if (color_0 == PSA_MeterColor_t.RED) {
            hdr.ethernet.etherType = 16w3;
        }
    }
    @name("cIngress.metered") table metered_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            color_it();
            NoAction_1();
        }
        psa_direct_meter = dmeter_0;
        default_action = NoAction_1();
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    apply {
        tbl_send_to_port.apply();
        metered_0.apply();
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
    @hidden action directmetercolorpsabmv2l99() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_directmetercolorpsabmv2l99 {
        actions = {
            directmetercolorpsabmv2l99();
        }
        const default_action = directmetercolorpsabmv2l99();
    }
    apply {
        tbl_directmetercolorpsabmv2l99.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action directmetercolorpsabmv2l111() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_directmetercolorpsabmv2l111 {
        actions = {
            directmetercolorpsabmv2l111();
        }
        const default_action = directmetercolorpsabmv2l111();
    }
    apply {
        tbl_directmetercolorpsabmv2l111.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
