#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<4>  a;
    int<4>  s;
    bit<8>  amt;
    bit<32> w;
    bit<8>  amt_w;
    bit<8>  path;
    bit<4>  a_shl;
    bit<4>  a_shr;
    int<4>  s_shr;
    bit<4>  padding;
    bit<32> w_shl;
    bit<32> w_shr;
}

struct Headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<ethernet_t>(h.eth_hdr);
        pkt.extract<H>(h.h);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @hidden action bmv2_shift_widths59() {
        h.h.path = 8w1;
    }
    @hidden action bmv2_shift_widths61() {
        h.h.path = 8w2;
    }
    @hidden action bmv2_shift_widths63() {
        h.h.path = 8w3;
    }
    @hidden action bmv2_shift_widths66() {
        h.h.path = h.h.path | 8w0x10;
    }
    @hidden action bmv2_shift_widths69() {
        h.h.path = h.h.path | 8w0x20;
    }
    @hidden action bmv2_shift_widths71() {
        h.h.a_shl = h.h.a << h.h.amt;
        h.h.a_shr = h.h.a >> h.h.amt;
        h.h.s_shr = h.h.s >> h.h.amt;
        h.h.w_shl = h.h.w << h.h.amt_w;
        h.h.w_shr = h.h.w >> h.h.amt_w;
    }
    @hidden table tbl_bmv2_shift_widths59 {
        actions = {
            bmv2_shift_widths59();
        }
        const default_action = bmv2_shift_widths59();
    }
    @hidden table tbl_bmv2_shift_widths61 {
        actions = {
            bmv2_shift_widths61();
        }
        const default_action = bmv2_shift_widths61();
    }
    @hidden table tbl_bmv2_shift_widths63 {
        actions = {
            bmv2_shift_widths63();
        }
        const default_action = bmv2_shift_widths63();
    }
    @hidden table tbl_bmv2_shift_widths66 {
        actions = {
            bmv2_shift_widths66();
        }
        const default_action = bmv2_shift_widths66();
    }
    @hidden table tbl_bmv2_shift_widths69 {
        actions = {
            bmv2_shift_widths69();
        }
        const default_action = bmv2_shift_widths69();
    }
    @hidden table tbl_bmv2_shift_widths71 {
        actions = {
            bmv2_shift_widths71();
        }
        const default_action = bmv2_shift_widths71();
    }
    apply {
        if (h.h.amt[3:0] == 4w0 && h.h.amt != 8w0) {
            tbl_bmv2_shift_widths59.apply();
        } else if (h.h.a << h.h.amt == 4w0 && h.h.a != 4w0) {
            tbl_bmv2_shift_widths61.apply();
        } else {
            tbl_bmv2_shift_widths63.apply();
        }
        if (h.h.s >> h.h.amt == -4s1) {
            tbl_bmv2_shift_widths66.apply();
        }
        if (h.h.w << h.h.amt_w == 32w0 && h.h.w != 32w0) {
            tbl_bmv2_shift_widths69.apply();
        }
        tbl_bmv2_shift_widths71.apply();
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
