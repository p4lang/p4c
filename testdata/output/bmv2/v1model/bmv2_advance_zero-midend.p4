#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

struct Headers {
    ethernet_t eth_hdr;
}

struct Meta {
}

parser p(packet_in pkt, out Headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition select(sm.packet_length) {
            32w14: skip;
            default: accept;
        }
    }
    state skip {
        pkt.advance((bit<32>)hdr.eth_hdr.eth_type << 3);
        transition accept;
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_advance_zero40() {
        h.eth_hdr.src_addr = 48w1;
    }
    @hidden action bmv2_advance_zero43() {
        h.eth_hdr.dst_addr = 48w1;
    }
    @hidden table tbl_bmv2_advance_zero40 {
        actions = {
            bmv2_advance_zero40();
        }
        const default_action = bmv2_advance_zero40();
    }
    @hidden table tbl_bmv2_advance_zero43 {
        actions = {
            bmv2_advance_zero43();
        }
        const default_action = bmv2_advance_zero43();
    }
    apply {
        if (h.eth_hdr.eth_type == 16w5) {
            tbl_bmv2_advance_zero40.apply();
        }
        if (sm.parser_error == error.NoError) {
            tbl_bmv2_advance_zero43.apply();
        }
    }
}

control vrfy(inout Headers h, inout Meta m) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
