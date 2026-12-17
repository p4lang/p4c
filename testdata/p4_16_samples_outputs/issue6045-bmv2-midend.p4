error {
    UnexpectedKind
}
#include <core.p4>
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
    @noWarn("unused") @name(".ingress_drop") action ingress_drop_0() {
        ostd.drop = true;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w2;
    }
    @hidden table tbl_ingress_drop {
        actions = {
            ingress_drop_0();
        }
        const default_action = ingress_drop_0();
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    apply {
        if (istd.parser_error == error.UnexpectedKind) {
            tbl_ingress_drop.apply();
        } else {
            tbl_send_to_port.apply();
        }
    }
}

control IngressDeparse(packet_out packet, out Metadata clone_i2e_meta, out Metadata resubmit_meta, out Metadata normal_meta, inout Headers hdr, in Metadata meta, in psa_ingress_output_metadata_t istd) {
    @hidden action issue6045bmv2l42() {
        packet.emit<TestHeader>(hdr.test);
    }
    @hidden table tbl_issue6045bmv2l42 {
        actions = {
            issue6045bmv2l42();
        }
        const default_action = issue6045bmv2l42();
    }
    apply {
        tbl_issue6045bmv2l42.apply();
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
    @hidden action issue6045bmv2l66() {
        packet.emit<TestHeader>(hdr.test);
    }
    @hidden table tbl_issue6045bmv2l66 {
        actions = {
            issue6045bmv2l66();
        }
        const default_action = issue6045bmv2l66();
    }
    apply {
        tbl_issue6045bmv2l66.apply();
    }
}

IngressPipeline<Headers, Metadata, Metadata, Metadata, Metadata, Metadata>(IngressParse(), IngressImpl(), IngressDeparse()) ip;
EgressPipeline<Headers, Metadata, Metadata, Metadata, Metadata, Metadata>(EgressParse(), EgressImpl(), EgressDeparse()) ep;
PSA_Switch<Headers, Metadata, Headers, Metadata, Metadata, Metadata, Metadata, Metadata, Metadata>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
