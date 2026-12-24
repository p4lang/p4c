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
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @name("cIngress.set_type") action set_type(@name("etherType") bit<16> etherType_1) {
        hdr.ethernet.etherType = etherType_1;
    }
    @name("cIngress.set_type") action set_type_1(@name("etherType") bit<16> etherType_2) {
        hdr.ethernet.etherType = etherType_2;
    }
    @name("cIngress.as") ActionSelector(PSA_HashAlgorithm_t.CRC32, 32w128, 32w16) as_0;
    @name("cIngress.selector_table") table selector_table_0 {
        actions = {
            set_type();
            NoAction_1();
        }
        psa_implementation = as_0;
        default_action = NoAction_1();
    }
    @name("cIngress.inline_selector_table") table inline_selector_table_0 {
        actions = {
            set_type_1();
            NoAction_2();
        }
        @name("inline_as") psa_implementation = ActionSelector(PSA_HashAlgorithm_t.CRC32, 32w128, 32w16);
        default_action = NoAction_2();
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    apply {
        tbl_send_to_port.apply();
        selector_table_0.apply();
        inline_selector_table_0.apply();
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
    @hidden action actionselectornokey96() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_actionselectornokey96 {
        actions = {
            actionselectornokey96();
        }
        const default_action = actionselectornokey96();
    }
    apply {
        tbl_actionselectornokey96.apply();
    }
}

control EgressDeparserImpl(packet_out buffer, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action actionselectornokey108() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_actionselectornokey108 {
        actions = {
            actionselectornokey108();
        }
        const default_action = actionselectornokey108();
    }
    apply {
        tbl_actionselectornokey108.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;
EgressPipeline<headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
