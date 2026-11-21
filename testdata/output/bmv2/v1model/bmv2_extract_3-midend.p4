#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<8> a;
    bit<8> b;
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
    @hidden action bmv2_extract_3l42() {
        sm.egress_spec = 9w0;
    }
    @hidden action bmv2_extract_3l44() {
        sm.egress_spec = 9w1;
    }
    @hidden action bmv2_extract_3l39() {
        h.eth_hdr.dst_addr = 48w0xffffffffffff;
        h.eth_hdr.src_addr = 48w0xffffffffffff;
    }
    @hidden table tbl_bmv2_extract_3l39 {
        actions = {
            bmv2_extract_3l39();
        }
        const default_action = bmv2_extract_3l39();
    }
    @hidden table tbl_bmv2_extract_3l42 {
        actions = {
            bmv2_extract_3l42();
        }
        const default_action = bmv2_extract_3l42();
    }
    @hidden table tbl_bmv2_extract_3l44 {
        actions = {
            bmv2_extract_3l44();
        }
        const default_action = bmv2_extract_3l44();
    }
    apply {
        tbl_bmv2_extract_3l39.apply();
        if (h.eth_hdr.eth_type == 16w3) {
            tbl_bmv2_extract_3l42.apply();
        } else {
            tbl_bmv2_extract_3l44.apply();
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
