#include <core.p4>
#include <bmv2/psa.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header output_data_t {
    bit<32> word0;
    bit<32> word1;
    bit<32> word2;
    bit<32> word3;
}

struct empty_metadata_t {
}

struct metadata_t {
}

struct headers_t {
    ethernet_t    ethernet;
    output_data_t output_data;
}

parser IngressParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t user_meta, in psa_ingress_parser_input_metadata_t istd, in empty_metadata_t resubmit_meta, in empty_metadata_t recirculate_meta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        pkt.extract<output_data_t>(hdr.output_data);
        transition accept;
    }
}

control cIngress(inout headers_t hdr, inout metadata_t user_meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.multicast_group = 32w0;
        ostd.egress_port = (bit<32>)hdr.ethernet.dstAddr;
    }
    @hidden action psaresubmit101() {
        hdr.ethernet.srcAddr = 48w256;
        ostd.resubmit = true;
    }
    @hidden action psaresubmit107() {
        hdr.ethernet.etherType = 16w0xf00d;
    }
    @hidden action psaresubmit54() {
        hdr.output_data.word0 = 32w1;
    }
    @hidden action psaresubmit56() {
        hdr.output_data.word0 = 32w2;
    }
    @hidden action psaresubmit58() {
        hdr.output_data.word0 = 32w3;
    }
    @hidden action psaresubmit60() {
        hdr.output_data.word0 = 32w4;
    }
    @hidden action psaresubmit62() {
        hdr.output_data.word0 = 32w5;
    }
    @hidden action psaresubmit64() {
        hdr.output_data.word0 = 32w6;
    }
    @hidden action psaresubmit66() {
        hdr.output_data.word0 = 32w7;
    }
    @hidden action psaresubmit52() {
        hdr.output_data.word0 = 32w8;
    }
    @hidden action psaresubmit94() {
        ostd.drop = false;
    }
    @hidden table tbl_psaresubmit94 {
        actions = {
            psaresubmit94();
        }
        const default_action = psaresubmit94();
    }
    @hidden table tbl_psaresubmit101 {
        actions = {
            psaresubmit101();
        }
        const default_action = psaresubmit101();
    }
    @hidden table tbl_psaresubmit107 {
        actions = {
            psaresubmit107();
        }
        const default_action = psaresubmit107();
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    @hidden table tbl_psaresubmit52 {
        actions = {
            psaresubmit52();
        }
        const default_action = psaresubmit52();
    }
    @hidden table tbl_psaresubmit54 {
        actions = {
            psaresubmit54();
        }
        const default_action = psaresubmit54();
    }
    @hidden table tbl_psaresubmit56 {
        actions = {
            psaresubmit56();
        }
        const default_action = psaresubmit56();
    }
    @hidden table tbl_psaresubmit58 {
        actions = {
            psaresubmit58();
        }
        const default_action = psaresubmit58();
    }
    @hidden table tbl_psaresubmit60 {
        actions = {
            psaresubmit60();
        }
        const default_action = psaresubmit60();
    }
    @hidden table tbl_psaresubmit62 {
        actions = {
            psaresubmit62();
        }
        const default_action = psaresubmit62();
    }
    @hidden table tbl_psaresubmit64 {
        actions = {
            psaresubmit64();
        }
        const default_action = psaresubmit64();
    }
    @hidden table tbl_psaresubmit66 {
        actions = {
            psaresubmit66();
        }
        const default_action = psaresubmit66();
    }
    apply {
        tbl_psaresubmit94.apply();
        if (istd.packet_path != PSA_PacketPath_t.RESUBMIT) {
            tbl_psaresubmit101.apply();
        } else {
            tbl_psaresubmit107.apply();
            tbl_send_to_port.apply();
            tbl_psaresubmit52.apply();
            if (istd.packet_path == PSA_PacketPath_t.NORMAL) {
                tbl_psaresubmit54.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_UNICAST) {
                tbl_psaresubmit56.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_MULTICAST) {
                tbl_psaresubmit58.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.CLONE_I2E) {
                tbl_psaresubmit60.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.CLONE_E2E) {
                tbl_psaresubmit62.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.RESUBMIT) {
                tbl_psaresubmit64.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.RECIRCULATE) {
                tbl_psaresubmit66.apply();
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
    @hidden action psaresubmit140() {
        buffer.emit<ethernet_t>(hdr.ethernet);
        buffer.emit<output_data_t>(hdr.output_data);
    }
    @hidden table tbl_psaresubmit140 {
        actions = {
            psaresubmit140();
        }
        const default_action = psaresubmit140();
    }
    apply {
        tbl_psaresubmit140.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action psaresubmit140_0() {
        buffer.emit<ethernet_t>(hdr.ethernet);
        buffer.emit<output_data_t>(hdr.output_data);
    }
    @hidden table tbl_psaresubmit140_0 {
        actions = {
            psaresubmit140_0();
        }
        const default_action = psaresubmit140_0();
    }
    apply {
        tbl_psaresubmit140_0.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
