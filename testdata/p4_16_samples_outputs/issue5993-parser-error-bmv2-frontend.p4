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

parser IngressParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in psa_ingress_parser_input_metadata_t istd, in empty_t resubmit_meta, in empty_t recirculate_meta) {
    @name("IngressParserImpl.ck") InternetChecksum() ck_0;
    state start {
        packet.extract<test_t>(hdr.test);
        ck_0.clear();
        ck_0.add<tuple<bit<16>>>({ hdr.test.data });
        verify(ck_0.get() == hdr.test.checksum, error.BadChecksum);
        transition accept;
    }
}

control IngressImpl(inout headers_t hdr, inout metadata_t meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("IngressImpl.meta") psa_ingress_output_metadata_t meta_0;
    @name("IngressImpl.egress_port") PortId_t egress_port_0;
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        meta_0 = ostd;
        egress_port_0 = (PortId_t)32w1;
        meta_0.drop = false;
        meta_0.multicast_group = (MulticastGroup_t)32w0;
        meta_0.egress_port = egress_port_0;
        ostd = meta_0;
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
    apply {
        errors_0.apply();
        send_to_port_0();
    }
}

control IngressDeparserImpl(packet_out packet, out empty_t clone_i2e_meta, out empty_t resubmit_meta, out empty_t normal_meta, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t istd) {
    apply {
        packet.emit<test_t>(hdr.test);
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
    apply {
        packet.emit<test_t>(hdr.test);
    }
}

IngressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(IngressParserImpl(), IngressImpl(), IngressDeparserImpl()) ingress;
EgressPipeline<headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t>(EgressParserImpl(), EgressImpl(), EgressDeparserImpl()) egress;
PSA_Switch<headers_t, metadata_t, headers_t, metadata_t, empty_t, empty_t, empty_t, empty_t, empty_t>(ingress, PacketReplicationEngine(), egress, BufferingQueueingEngine()) main;
