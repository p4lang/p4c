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
    H          h;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition select(sm.ingress_port) {
            9w255: parse_h;
            default: accept;
        }
    }
    state parse_h {
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_parse_1l52() {
        h.h.a = 8w0xa;
        h.h.b = 8w0xb;
    }
    @hidden action bmv2_parse_1l47() {
        h.eth_hdr.dst_addr = 48w0xffffffffffff;
        h.eth_hdr.src_addr = 48w0xffffffffffff;
        h.eth_hdr.eth_type = 16w0xffff;
    }
    @hidden table tbl_bmv2_parse_1l47 {
        actions = {
            bmv2_parse_1l47();
        }
        const default_action = bmv2_parse_1l47();
    }
    @hidden table tbl_bmv2_parse_1l52 {
        actions = {
            bmv2_parse_1l52();
        }
        const default_action = bmv2_parse_1l52();
    }
    apply {
        tbl_bmv2_parse_1l47.apply();
        if (h.h.isValid()) {
            tbl_bmv2_parse_1l52.apply();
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
        pkt.emit<H>(h.h);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
