#include <core.p4>
#include <bmv2/psa.p4>

header ByteHeader {
    bit<8> kind;
}

struct PacketHeaders {
    ByteHeader byte;
}

struct Scratch {
}

parser IngressParseImpl(packet_in packet, out PacketHeaders hdr, inout Scratch meta, in psa_ingress_parser_input_metadata_t istd, in Scratch resubmit_meta, in Scratch recirculate_meta) {
    state start {
        packet.extract<ByteHeader>(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            8w3: accept;
        }
    }
}

control IngressControlImpl(inout PacketHeaders hdr, inout Scratch meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("IngressControlImpl.meta") psa_ingress_output_metadata_t meta_0;
    @name("IngressControlImpl.egress_port") PortId_t egress_port_0;
    @name("IngressControlImpl.meta") psa_ingress_output_metadata_t meta_3;
    @name("IngressControlImpl.egress_port") PortId_t egress_port_3;
    @noWarn("unused") @name(".send_to_port") action send_to_port_1() {
        meta_0 = ostd;
        egress_port_0 = (PortId_t)32w1;
        meta_0.drop = false;
        meta_0.multicast_group = (MulticastGroup_t)32w0;
        meta_0.egress_port = egress_port_0;
        ostd = meta_0;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_2() {
        meta_3 = ostd;
        egress_port_3 = (PortId_t)32w2;
        meta_3.drop = false;
        meta_3.multicast_group = (MulticastGroup_t)32w0;
        meta_3.egress_port = egress_port_3;
        ostd = meta_3;
    }
    apply {
        if (istd.parser_error == error.NoMatch) {
            send_to_port_1();
        } else {
            send_to_port_2();
        }
    }
}

control IngressDeparseImpl(packet_out packet, out Scratch clone_i2e_meta, out Scratch resubmit_meta, out Scratch normal_meta, inout PacketHeaders hdr, in Scratch meta, in psa_ingress_output_metadata_t istd) {
    apply {
        packet.emit<ByteHeader>(hdr.byte);
    }
}

parser EgressParseImpl(packet_in packet, out PacketHeaders hdr, inout Scratch meta, in psa_egress_parser_input_metadata_t istd, in Scratch normal_meta, in Scratch clone_i2e_meta, in Scratch clone_e2e_meta) {
    state start {
        packet.extract<ByteHeader>(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            8w2: accept;
        }
    }
}

control EgressControlImpl(inout PacketHeaders hdr, inout Scratch meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    apply {
        if (istd.parser_error == error.NoMatch) {
            hdr.byte.kind = 8w0xe3;
        }
    }
}

control EgressDeparseImpl(packet_out packet, out Scratch clone_e2e_meta, out Scratch recirculate_meta, inout PacketHeaders hdr, in Scratch meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    apply {
        packet.emit<ByteHeader>(hdr.byte);
    }
}

IngressPipeline<PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch>(IngressParseImpl(), IngressControlImpl(), IngressDeparseImpl()) ip;
EgressPipeline<PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch>(EgressParseImpl(), EgressControlImpl(), EgressDeparseImpl()) ep;
PSA_Switch<PacketHeaders, Scratch, PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch, Scratch>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
