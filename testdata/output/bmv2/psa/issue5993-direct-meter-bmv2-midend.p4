#include <core.p4>
#include <bmv2/psa.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    PSA_MeterColor_t color;
}

struct empty_t {
}

parser IngressParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in psa_ingress_parser_input_metadata_t istd, in empty_t resubmit_meta, in empty_t recirculate_meta) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control IngressImpl(inout headers_t hdr, inout metadata_t meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("IngressImpl.meter") DirectMeter(PSA_MeterType_t.PACKETS) meter_0;
    @name("IngressImpl.meter_and_forward") action meter_and_forward() {
        meta.color = meter_0.execute();
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @name("IngressImpl.forwarding") table forwarding_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            meter_and_forward();
        }
        default_action = meter_and_forward();
        psa_direct_meter = meter_0;
    }
    apply {
        forwarding_0.apply();
    }
}

control IngressDeparserImpl(packet_out packet, out empty_t clone_i2e_meta, out empty_t resubmit_meta, out empty_t normal_meta, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t istd) {
    @hidden action issue5993directmeterbmv2l69() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_issue5993directmeterbmv2l69 {
        actions = {
            issue5993directmeterbmv2l69();
        }
        const default_action = issue5993directmeterbmv2l69();
    }
    apply {
        tbl_issue5993directmeterbmv2l69.apply();
    }
}

parser EgressParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in psa_egress_parser_input_metadata_t istd, in empty_t normal_meta, in empty_t clone_i2e_meta, in empty_t clone_e2e_meta) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control EgressImpl(inout headers_t hdr, inout metadata_t meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    apply {
    }
}

control EgressDeparserImpl(packet_out packet, out empty_t clone_e2e_meta, out empty_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action issue5993directmeterbmv2l101() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_issue5993directmeterbmv2l101 {
        actions = {
            issue5993directmeterbmv2l101();
        }
        const default_action = issue5993directmeterbmv2l101();
    }
    apply {
        tbl_issue5993directmeterbmv2l101.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(IngressParserImpl(), IngressImpl(), IngressDeparserImpl()) ingress;
EgressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(EgressParserImpl(), EgressImpl(), EgressDeparserImpl()) egress;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t, empty_t>(ingress, PacketReplicationEngine(), egress, BufferingQueueingEngine()) main;
