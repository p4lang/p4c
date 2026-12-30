#include <core.p4>

error {
    UnexpectedKind
}
#include <bmv2/psa.p4>

header TestHeader {
    bit<8> kind;
}

struct Headers {
    TestHeader test;
}

struct Metadata {
}

parser IngressParse(packet_in packet, out Headers hdr, inout Metadata meta, in psa_ingress_parser_input_metadata_t istd, in Metadata resubmit_meta, in Metadata recirculate_meta) {
    state start {
        packet.extract<TestHeader>(hdr.test);
        verify(hdr.test.kind == 8w1, error.UnexpectedKind);
        transition accept;
    }
}

control IngressImpl(inout Headers hdr, inout Metadata meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("IngressImpl.meta") psa_ingress_output_metadata_t meta_0;
    @name("IngressImpl.meta") psa_ingress_output_metadata_t meta_1;
    @name("IngressImpl.egress_port") PortId_t egress_port_0;
    @noWarn("unused") @name(".ingress_drop") action ingress_drop_0() {
        meta_0 = ostd;
        meta_0.drop = true;
        ostd = meta_0;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        meta_1 = ostd;
        egress_port_0 = (PortId_t)32w2;
        meta_1.drop = false;
        meta_1.multicast_group = (MulticastGroup_t)32w0;
        meta_1.egress_port = egress_port_0;
        ostd = meta_1;
    }
    apply {
        if (istd.parser_error == error.UnexpectedKind) {
            ingress_drop_0();
        } else {
            send_to_port_0();
        }
    }
}

control IngressDeparse(packet_out packet, out Metadata clone_i2e_meta, out Metadata resubmit_meta, out Metadata normal_meta, inout Headers hdr, in Metadata meta, in psa_ingress_output_metadata_t istd) {
    apply {
        packet.emit<TestHeader>(hdr.test);
    }
}

parser EgressParse(packet_in packet, out Headers hdr, inout Metadata meta, in psa_egress_parser_input_metadata_t istd, in Metadata normal_meta, in Metadata clone_i2e_meta, in Metadata clone_e2e_meta) {
    state start {
        packet.extract<TestHeader>(hdr.test);
        transition accept;
    }
}

control EgressImpl(inout Headers hdr, inout Metadata meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    apply {
    }
}

control EgressDeparse(packet_out packet, out Metadata clone_e2e_meta, out Metadata recirculate_meta, inout Headers hdr, in Metadata meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    apply {
        packet.emit<TestHeader>(hdr.test);
    }
}

IngressPipeline<Headers, Metadata, Metadata, Metadata, Metadata, Metadata>(IngressParse(), IngressImpl(), IngressDeparse()) ip;
EgressPipeline<Headers, Metadata, Metadata, Metadata, Metadata, Metadata>(EgressParse(), EgressImpl(), EgressDeparse()) ep;
PSA_Switch<Headers, Metadata, Headers, Metadata, Metadata, Metadata, Metadata, Metadata, Metadata>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
