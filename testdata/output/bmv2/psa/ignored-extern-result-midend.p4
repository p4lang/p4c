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
    @name("cIngress.meter0") Meter<bit<8>>(32w2, PSA_MeterType_t.PACKETS) meter0_0;
    @name("cIngress.random0") Random<bit<8>>(8w1, 8w5) random0_0;
    @name("cIngress.dmeter") DirectMeter(PSA_MeterType_t.PACKETS) dmeter_0;
    @name("cIngress.set_src") action set_src(@name("src") bit<48> src_1) {
        dmeter_0.execute();
        hdr.ethernet.src = src_1;
    }
    @name("cIngress.metered") table metered_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            set_src();
            NoAction_1();
        }
        psa_direct_meter = dmeter_0;
        default_action = NoAction_1();
    }
    @hidden action ignoredexternresult73() {
        hdr.ethernet.etherType = 16w1;
    }
    @hidden action ignoredexternresult75() {
        hdr.ethernet.etherType = 16w2;
    }
    @hidden action ignoredexternresult77() {
        hdr.ethernet.etherType = 16w3;
    }
    @hidden action ignoredexternresult67() {
        random0_0.read();
        meter0_0.execute(8w0);
        meter0_0.execute(8w0, PSA_MeterColor_t.GREEN);
        color_0 = meter0_0.execute(8w0);
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    @hidden table tbl_ignoredexternresult67 {
        actions = {
            ignoredexternresult67();
        }
        const default_action = ignoredexternresult67();
    }
    @hidden table tbl_ignoredexternresult73 {
        actions = {
            ignoredexternresult73();
        }
        const default_action = ignoredexternresult73();
    }
    @hidden table tbl_ignoredexternresult75 {
        actions = {
            ignoredexternresult75();
        }
        const default_action = ignoredexternresult75();
    }
    @hidden table tbl_ignoredexternresult77 {
        actions = {
            ignoredexternresult77();
        }
        const default_action = ignoredexternresult77();
    }
    apply {
        tbl_send_to_port.apply();
        metered_0.apply();
        tbl_ignoredexternresult67.apply();
        if (color_0 == PSA_MeterColor_t.GREEN) {
            tbl_ignoredexternresult73.apply();
        } else if (color_0 == PSA_MeterColor_t.YELLOW) {
            tbl_ignoredexternresult75.apply();
        } else {
            tbl_ignoredexternresult77.apply();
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
    @hidden action ignoredexternresult110() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_ignoredexternresult110 {
        actions = {
            ignoredexternresult110();
        }
        const default_action = ignoredexternresult110();
    }
    apply {
        tbl_ignoredexternresult110.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action ignoredexternresult122() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_ignoredexternresult122 {
        actions = {
            ignoredexternresult122();
        }
        const default_action = ignoredexternresult122();
    }
    apply {
        tbl_ignoredexternresult122.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
