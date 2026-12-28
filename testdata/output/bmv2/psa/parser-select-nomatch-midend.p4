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
            default: noMatch;
        }
    }
    state noMatch {
        verify(false, error.NoMatch);
        transition reject;
    }
}

control IngressControlImpl(inout PacketHeaders hdr, inout Scratch meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @noWarn("unused") @name(".send_to_port") action send_to_port_1() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w1;
    }
    @noWarn("unused") @name(".send_to_port") action send_to_port_2() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = 32w2;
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
    apply {
        if (istd.parser_error == error.NoMatch) {
            tbl_send_to_port.apply();
        } else {
            tbl_send_to_port_0.apply();
        }
    }
}

control IngressDeparseImpl(packet_out packet, out Scratch clone_i2e_meta, out Scratch resubmit_meta, out Scratch normal_meta, inout PacketHeaders hdr, in Scratch meta, in psa_ingress_output_metadata_t istd) {
    @hidden action parserselectnomatch42() {
        packet.emit<ByteHeader>(hdr.byte);
    }
    @hidden table tbl_parserselectnomatch42 {
        actions = {
            parserselectnomatch42();
        }
        const default_action = parserselectnomatch42();
    }
    apply {
        tbl_parserselectnomatch42.apply();
    }
}

parser EgressParseImpl(packet_in packet, out PacketHeaders hdr, inout Scratch meta, in psa_egress_parser_input_metadata_t istd, in Scratch normal_meta, in Scratch clone_i2e_meta, in Scratch clone_e2e_meta) {
    state start {
        packet.extract<ByteHeader>(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            8w2: accept;
            default: noMatch_0;
        }
    }
    state noMatch_0 {
        verify(false, error.NoMatch);
        transition reject;
    }
}

control EgressControlImpl(inout PacketHeaders hdr, inout Scratch meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    @hidden action parserselectnomatch63() {
        hdr.byte.kind = 8w0xe3;
    }
    @hidden table tbl_parserselectnomatch63 {
        actions = {
            parserselectnomatch63();
        }
        const default_action = parserselectnomatch63();
    }
    apply {
        if (istd.parser_error == error.NoMatch) {
            tbl_parserselectnomatch63.apply();
        }
    }
}

control EgressDeparseImpl(packet_out packet, out Scratch clone_e2e_meta, out Scratch recirculate_meta, inout PacketHeaders hdr, in Scratch meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action parserselectnomatch73() {
        packet.emit<ByteHeader>(hdr.byte);
    }
    @hidden table tbl_parserselectnomatch73 {
        actions = {
            parserselectnomatch73();
        }
        const default_action = parserselectnomatch73();
    }
    apply {
        tbl_parserselectnomatch73.apply();
    }
}

IngressPipeline<PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch>(IngressParseImpl(), IngressControlImpl(), IngressDeparseImpl()) ip;
EgressPipeline<PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch>(EgressParseImpl(), EgressControlImpl(), EgressDeparseImpl()) ep;
PSA_Switch<PacketHeaders, Scratch, PacketHeaders, Scratch, Scratch, Scratch, Scratch, Scratch, Scratch>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
