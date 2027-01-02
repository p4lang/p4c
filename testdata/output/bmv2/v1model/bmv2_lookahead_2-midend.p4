#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header h_t {
    bit<32> f1;
    bit<32> f2;
}

struct headers_t {
    h_t h;
}

struct user_metadata_t {
}

parser InParser(packet_in pkt, out headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    state start {
        pkt.extract<h_t>(hdr.h);
        hdr.h.setValid();
        hdr.h.f1 = pkt.lookahead<bit<32>>();
        pkt.advance(32w40);
        hdr.h.f2 = pkt.lookahead<bit<32>>();
        pkt.advance((hdr.h.f2 & 32w8) + 32w40);
        transition accept;
    }
}

control SwitchIngress(inout headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    @hidden action bmv2_lookahead_2l49() {
        hdr.h.f1 = 32w0xffffffff;
    }
    @hidden action bmv2_lookahead_2l53() {
        hdr.h.f2 = 32w12;
    }
    @hidden action bmv2_lookahead_2l55() {
        hdr.h.f2 = 32w17;
    }
    @hidden action bmv2_lookahead_2l57() {
        hdr.h.f2 = 32w19;
    }
    @hidden table tbl_bmv2_lookahead_2l49 {
        actions = {
            bmv2_lookahead_2l49();
        }
        const default_action = bmv2_lookahead_2l49();
    }
    @hidden table tbl_bmv2_lookahead_2l53 {
        actions = {
            bmv2_lookahead_2l53();
        }
        const default_action = bmv2_lookahead_2l53();
    }
    @hidden table tbl_bmv2_lookahead_2l55 {
        actions = {
            bmv2_lookahead_2l55();
        }
        const default_action = bmv2_lookahead_2l55();
    }
    @hidden table tbl_bmv2_lookahead_2l57 {
        actions = {
            bmv2_lookahead_2l57();
        }
        const default_action = bmv2_lookahead_2l57();
    }
    apply {
        if (ig_intr_md.parser_error == error.PacketTooShort) {
            tbl_bmv2_lookahead_2l49.apply();
        }
        if (ig_intr_md.packet_length == 32w12) {
            tbl_bmv2_lookahead_2l53.apply();
        } else if (ig_intr_md.packet_length == 32w17) {
            tbl_bmv2_lookahead_2l55.apply();
        } else if (ig_intr_md.packet_length == 32w19) {
            tbl_bmv2_lookahead_2l57.apply();
        }
    }
}

control SwitchEgress(inout headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    apply {
    }
}

control vrfy(inout headers_t h, inout user_metadata_t meta) {
    apply {
    }
}

control update(inout headers_t h, inout user_metadata_t m) {
    apply {
    }
}

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit<h_t>(h.h);
    }
}

V1Switch<headers_t, user_metadata_t>(InParser(), vrfy(), SwitchIngress(), SwitchEgress(), update(), deparser()) main;
