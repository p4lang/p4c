#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
    bit<32> index;
}

header H1 {
    bit<8> a;
}

header H2 {
    bit<16> b;
}

struct headers {
    ethernet_t eth_hdr;
    H1         hu_h1;
    H2         hu_h2;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_valid_hu50() {
        h.eth_hdr.setValid();
        h.eth_hdr.dst_addr = 48w0;
        h.eth_hdr.src_addr = 48w0;
        h.eth_hdr.eth_type = 16w0;
        h.eth_hdr.index = 32w0;
    }
    @hidden action bmv2_valid_hu58() {
        h.hu_h2.setValid();
        h.hu_h2.b = 16w1;
        h.hu_h1.setInvalid();
    }
    @hidden action bmv2_valid_hu53() {
        h.hu_h2.setValid();
        h.hu_h1.setInvalid();
        h.hu_h2.setValid();
        h.hu_h2.b = 16w3;
        h.hu_h1.setInvalid();
        h.hu_h1.setValid();
        h.hu_h2.setInvalid();
        h.hu_h1.setValid();
        h.hu_h1.a = 8w1;
        h.hu_h2.setInvalid();
    }
    @hidden action bmv2_valid_hu60() {
        h.hu_h2.setValid();
        h.hu_h1.setInvalid();
        h.hu_h2.setValid();
        h.hu_h2.b = 16w10;
        h.hu_h1.setInvalid();
    }
    @hidden action bmv2_valid_hu63() {
        h.hu_h1.setValid();
        h.hu_h2.setInvalid();
        h.hu_h1.setValid();
        h.hu_h1.a = 8w20;
        h.hu_h2.setInvalid();
    }
    @hidden table tbl_bmv2_valid_hu50 {
        actions = {
            bmv2_valid_hu50();
        }
        const default_action = bmv2_valid_hu50();
    }
    @hidden table tbl_bmv2_valid_hu53 {
        actions = {
            bmv2_valid_hu53();
        }
        const default_action = bmv2_valid_hu53();
    }
    @hidden table tbl_bmv2_valid_hu58 {
        actions = {
            bmv2_valid_hu58();
        }
        const default_action = bmv2_valid_hu58();
    }
    @hidden table tbl_bmv2_valid_hu60 {
        actions = {
            bmv2_valid_hu60();
        }
        const default_action = bmv2_valid_hu60();
    }
    @hidden table tbl_bmv2_valid_hu63 {
        actions = {
            bmv2_valid_hu63();
        }
        const default_action = bmv2_valid_hu63();
    }
    apply {
        if (h.eth_hdr.isValid()) {
            ;
        } else {
            tbl_bmv2_valid_hu50.apply();
        }
        tbl_bmv2_valid_hu53.apply();
        if (h.hu_h2.isValid()) {
            tbl_bmv2_valid_hu58.apply();
        }
        if (h.eth_hdr.index > 32w5) {
            tbl_bmv2_valid_hu60.apply();
        } else {
            tbl_bmv2_valid_hu63.apply();
        }
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

control update(inout headers hdr, inout Meta m) {
    apply {
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H1>(h.hu_h1);
        pkt.emit<H2>(h.hu_h2);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
