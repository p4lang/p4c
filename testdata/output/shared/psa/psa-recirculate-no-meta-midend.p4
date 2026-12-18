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
    @name("cIngress.int_packet_path") bit<32> int_packet_path_0;
    @noWarn("unused") @name(".send_to_port") action send_to_port_1() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = (bit<32>)hdr.ethernet.dstAddr;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_2() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w0xfffffffa;
    }
    @name("cIngress.record_ingress_ports_in_pkt") action record_ingress_ports_in_pkt() {
        hdr.output_data.word1 = (bit<32>)istd.ingress_port;
    }
    @hidden action psarecirculatenometa47() {
        int_packet_path_0 = 32w1;
    }
    @hidden action psarecirculatenometa49() {
        int_packet_path_0 = 32w2;
    }
    @hidden action psarecirculatenometa51() {
        int_packet_path_0 = 32w3;
    }
    @hidden action psarecirculatenometa53() {
        int_packet_path_0 = 32w4;
    }
    @hidden action psarecirculatenometa55() {
        int_packet_path_0 = 32w5;
    }
    @hidden action psarecirculatenometa57() {
        int_packet_path_0 = 32w6;
    }
    @hidden action psarecirculatenometa59() {
        int_packet_path_0 = 32w7;
    }
    @hidden action psarecirculatenometa45() {
        int_packet_path_0 = 32w8;
    }
    @hidden action psarecirculatenometa101() {
        hdr.output_data.word2 = int_packet_path_0;
    }
    @hidden action psarecirculatenometa106() {
        hdr.output_data.word0 = int_packet_path_0;
    }
    @hidden table tbl_record_ingress_ports_in_pkt {
        actions = {
            record_ingress_ports_in_pkt();
        }
        const default_action = record_ingress_ports_in_pkt();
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
    @hidden table tbl_psarecirculatenometa45 {
        actions = {
            psarecirculatenometa45();
        }
        const default_action = psarecirculatenometa45();
    }
    @hidden table tbl_psarecirculatenometa47 {
        actions = {
            psarecirculatenometa47();
        }
        const default_action = psarecirculatenometa47();
    }
    @hidden table tbl_psarecirculatenometa49 {
        actions = {
            psarecirculatenometa49();
        }
        const default_action = psarecirculatenometa49();
    }
    @hidden table tbl_psarecirculatenometa51 {
        actions = {
            psarecirculatenometa51();
        }
        const default_action = psarecirculatenometa51();
    }
    @hidden table tbl_psarecirculatenometa53 {
        actions = {
            psarecirculatenometa53();
        }
        const default_action = psarecirculatenometa53();
    }
    @hidden table tbl_psarecirculatenometa55 {
        actions = {
            psarecirculatenometa55();
        }
        const default_action = psarecirculatenometa55();
    }
    @hidden table tbl_psarecirculatenometa57 {
        actions = {
            psarecirculatenometa57();
        }
        const default_action = psarecirculatenometa57();
    }
    @hidden table tbl_psarecirculatenometa59 {
        actions = {
            psarecirculatenometa59();
        }
        const default_action = psarecirculatenometa59();
    }
    @hidden table tbl_psarecirculatenometa101 {
        actions = {
            psarecirculatenometa101();
        }
        const default_action = psarecirculatenometa101();
    }
    @hidden table tbl_psarecirculatenometa106 {
        actions = {
            psarecirculatenometa106();
        }
        const default_action = psarecirculatenometa106();
    }
    apply {
        if (hdr.ethernet.dstAddr[3:0] >= 4w4) {
            tbl_record_ingress_ports_in_pkt.apply();
            tbl_send_to_port.apply();
        } else {
            tbl_send_to_port_0.apply();
        }
        tbl_psarecirculatenometa45.apply();
        if (istd.packet_path == PSA_PacketPath_t.NORMAL) {
            tbl_psarecirculatenometa47.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_UNICAST) {
            tbl_psarecirculatenometa49.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_MULTICAST) {
            tbl_psarecirculatenometa51.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.CLONE_I2E) {
            tbl_psarecirculatenometa53.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.CLONE_E2E) {
            tbl_psarecirculatenometa55.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.RESUBMIT) {
            tbl_psarecirculatenometa57.apply();
        } else if (istd.packet_path == PSA_PacketPath_t.RECIRCULATE) {
            tbl_psarecirculatenometa59.apply();
        }
        if (istd.packet_path == PSA_PacketPath_t.RECIRCULATE) {
            tbl_psarecirculatenometa101.apply();
        } else {
            tbl_psarecirculatenometa106.apply();
        }
    }
}

parser EgressParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t user_meta, in psa_egress_parser_input_metadata_t istd, in empty_metadata_t normal_meta, in empty_metadata_t clone_i2e_meta, in empty_metadata_t clone_e2e_meta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        pkt.extract<output_data_t>(hdr.output_data);
        transition accept;
    }
}

control cEgress(inout headers_t hdr, inout metadata_t user_meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    @name("cEgress.add") action add_1() {
        hdr.ethernet.dstAddr = hdr.ethernet.dstAddr + hdr.ethernet.srcAddr;
    }
    @name("cEgress.e") table e_0 {
        actions = {
            add_1();
        }
        default_action = add_1();
    }
    @hidden action psarecirculatenometa47_0() {
        hdr.output_data.word3 = 32w1;
    }
    @hidden action psarecirculatenometa49_0() {
        hdr.output_data.word3 = 32w2;
    }
    @hidden action psarecirculatenometa51_0() {
        hdr.output_data.word3 = 32w3;
    }
    @hidden action psarecirculatenometa53_0() {
        hdr.output_data.word3 = 32w4;
    }
    @hidden action psarecirculatenometa55_0() {
        hdr.output_data.word3 = 32w5;
    }
    @hidden action psarecirculatenometa57_0() {
        hdr.output_data.word3 = 32w6;
    }
    @hidden action psarecirculatenometa59_0() {
        hdr.output_data.word3 = 32w7;
    }
    @hidden action psarecirculatenometa45_0() {
        hdr.output_data.word3 = 32w8;
    }
    @hidden table tbl_psarecirculatenometa45_0 {
        actions = {
            psarecirculatenometa45_0();
        }
        const default_action = psarecirculatenometa45_0();
    }
    @hidden table tbl_psarecirculatenometa47_0 {
        actions = {
            psarecirculatenometa47_0();
        }
        const default_action = psarecirculatenometa47_0();
    }
    @hidden table tbl_psarecirculatenometa49_0 {
        actions = {
            psarecirculatenometa49_0();
        }
        const default_action = psarecirculatenometa49_0();
    }
    @hidden table tbl_psarecirculatenometa51_0 {
        actions = {
            psarecirculatenometa51_0();
        }
        const default_action = psarecirculatenometa51_0();
    }
    @hidden table tbl_psarecirculatenometa53_0 {
        actions = {
            psarecirculatenometa53_0();
        }
        const default_action = psarecirculatenometa53_0();
    }
    @hidden table tbl_psarecirculatenometa55_0 {
        actions = {
            psarecirculatenometa55_0();
        }
        const default_action = psarecirculatenometa55_0();
    }
    @hidden table tbl_psarecirculatenometa57_0 {
        actions = {
            psarecirculatenometa57_0();
        }
        const default_action = psarecirculatenometa57_0();
    }
    @hidden table tbl_psarecirculatenometa59_0 {
        actions = {
            psarecirculatenometa59_0();
        }
        const default_action = psarecirculatenometa59_0();
    }
    apply {
        e_0.apply();
        if (istd.egress_port == 32w0xfffffffa) {
            tbl_psarecirculatenometa45_0.apply();
            if (istd.packet_path == PSA_PacketPath_t.NORMAL) {
                tbl_psarecirculatenometa47_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_UNICAST) {
                tbl_psarecirculatenometa49_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.NORMAL_MULTICAST) {
                tbl_psarecirculatenometa51_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.CLONE_I2E) {
                tbl_psarecirculatenometa53_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.CLONE_E2E) {
                tbl_psarecirculatenometa55_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.RESUBMIT) {
                tbl_psarecirculatenometa57_0.apply();
            } else if (istd.packet_path == PSA_PacketPath_t.RECIRCULATE) {
                tbl_psarecirculatenometa59_0.apply();
            }
        }
    }
}

control IngressDeparserImpl(packet_out buffer, out empty_metadata_t clone_i2e_meta, out empty_metadata_t resubmit_meta, out empty_metadata_t normal_meta, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t istd) {
    @hidden action psarecirculatenometa150() {
        buffer.emit<ethernet_t>(hdr.ethernet);
        buffer.emit<output_data_t>(hdr.output_data);
    }
    @hidden table tbl_psarecirculatenometa150 {
        actions = {
            psarecirculatenometa150();
        }
        const default_action = psarecirculatenometa150();
    }
    apply {
        tbl_psarecirculatenometa150.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action psarecirculatenometa150_0() {
        buffer.emit<ethernet_t>(hdr.ethernet);
        buffer.emit<output_data_t>(hdr.output_data);
    }
    @hidden table tbl_psarecirculatenometa150_0 {
        actions = {
            psarecirculatenometa150_0();
        }
        const default_action = psarecirculatenometa150_0();
    }
    apply {
        tbl_psarecirculatenometa150_0.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
