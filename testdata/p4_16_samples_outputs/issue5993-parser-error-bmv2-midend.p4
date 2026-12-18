error {
    BadChecksum
}
#include <core.p4>
#include <bmv2/psa.p4>

header test_t {
    bit<16> checksum;
    bit<16> data;
}

struct headers_t {
    test_t test;
}

struct metadata_t {
}

struct empty_t {
}

struct tuple_0 {
    bit<16> f0;
}

parser IngressParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in psa_ingress_parser_input_metadata_t istd, in empty_t resubmit_meta, in empty_t recirculate_meta) {
    @name("IngressParserImpl.ck") InternetChecksum() ck_0;
    state start {
        packet.extract<test_t>(hdr.test);
        ck_0.clear();
        ck_0.add<tuple_0>((tuple_0){f0 = hdr.test.data});
        verify(ck_0.get() == hdr.test.checksum, error.BadChecksum);
        transition accept;
    }
}

control IngressImpl(inout headers_t hdr, inout metadata_t meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @name("IngressImpl.mark") action mark(@name("value") bit<16> value_1) {
        hdr.test.data = value_1;
    }
    @name("IngressImpl.errors") table errors_0 {
        key = {
            istd.parser_error: exact @name("istd.parser_error");
        }
        actions = {
            mark();
        }
        const default_action = mark(16w0xcccc);
        const entries = {
                        error.NoError : mark(16w0xbbbb);
                        error.BadChecksum : mark(16w0xaaaa);
        }
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    apply {
        errors_0.apply();
        tbl_send_to_port.apply();
    }
}

control IngressDeparserImpl(packet_out packet, out empty_t clone_i2e_meta, out empty_t resubmit_meta, out empty_t normal_meta, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t istd) {
    @hidden action issue5993parsererrorbmv2l60() {
        packet.emit<test_t>(hdr.test);
    }
    @hidden table tbl_issue5993parsererrorbmv2l60 {
        actions = {
            issue5993parsererrorbmv2l60();
        }
        const default_action = issue5993parsererrorbmv2l60();
    }
    apply {
        tbl_issue5993parsererrorbmv2l60.apply();
    }
}

parser EgressParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in psa_egress_parser_input_metadata_t istd, in empty_t normal_meta, in empty_t clone_i2e_meta, in empty_t clone_e2e_meta) {
    state start {
        packet.extract<test_t>(hdr.test);
        transition accept;
    }
}

control EgressImpl(inout headers_t hdr, inout metadata_t meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    apply {
    }
}

control EgressDeparserImpl(packet_out packet, out empty_t clone_e2e_meta, out empty_t recirculate_meta, inout headers_t hdr, in metadata_t meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action issue5993parsererrorbmv2l90() {
        packet.emit<test_t>(hdr.test);
    }
    @hidden table tbl_issue5993parsererrorbmv2l90 {
        actions = {
            issue5993parsererrorbmv2l90();
        }
        const default_action = issue5993parsererrorbmv2l90();
    }
    apply {
        tbl_issue5993parsererrorbmv2l90.apply();
    }
}

IngressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(IngressParserImpl(), IngressImpl(), IngressDeparserImpl()) ingress;
EgressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(EgressParserImpl(), EgressImpl(), EgressDeparserImpl()) egress;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t, empty_t>(ingress, PacketReplicationEngine(), egress, BufferingQueueingEngine()) main;
