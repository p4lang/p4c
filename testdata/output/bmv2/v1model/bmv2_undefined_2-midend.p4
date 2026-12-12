#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

struct headers {
    ethernet_t eth_hdr;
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
    @name("ingress.tmp") bit<48> tmp_0;
    @hidden action bmv2_undefined_2l36() {
        h.eth_hdr.dst_addr = 48w0xffffffffffff;
        h.eth_hdr.src_addr = 48w0xffffffffffff;
        h.eth_hdr.eth_type = 16w0xffff;
    }
    @hidden action bmv2_undefined_2l40() {
        h.eth_hdr.dst_addr = 48w1;
        h.eth_hdr.src_addr = 48w1;
        h.eth_hdr.eth_type = 16w1;
    }
    @hidden table tbl_bmv2_undefined_2l36 {
        actions = {
            bmv2_undefined_2l36();
        }
        const default_action = bmv2_undefined_2l36();
    }
    @hidden table tbl_bmv2_undefined_2l40 {
        actions = {
            bmv2_undefined_2l40();
        }
        const default_action = bmv2_undefined_2l40();
    }
    apply {
        if (tmp_0 == 48w1) {
            tbl_bmv2_undefined_2l36.apply();
        } else {
            tbl_bmv2_undefined_2l40.apply();
        }
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

control update(inout headers h, inout Meta m) {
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
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
