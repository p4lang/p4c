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
        transition parse_eth;
    }
    state parse_eth {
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
    apply {
        h.eth_hdr.dst_addr = 48w0xffffffffffff;
        h.eth_hdr.src_addr = 48w0xffffffffffff;
        h.eth_hdr.eth_type = 16w0xffff;
        if (h.h.isValid()) {
            h.h.a = 8w0xa;
            h.h.b = 8w0xb;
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
        pkt.emit<headers>(h);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
