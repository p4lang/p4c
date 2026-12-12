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

header_union HU1 {
    H1 h1;
    H2 h2;
}

struct headers {
    ethernet_t eth_hdr;
    HU1        hu;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        transition parse_hdrs;
    }
    state parse_hdrs {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (h.eth_hdr.isValid()) {
            ;
        } else {
            h.eth_hdr = (ethernet_t){dst_addr = 48w0,src_addr = 48w0,eth_type = 16w0,index = 32w0};
        }
        h.hu.h2.setValid();
        h.hu.h2.b = 16w3;
        h.hu.h1.setValid();
        h.hu.h1.a = 8w1;
        if (h.hu.h2.isValid()) {
            h.hu.h2.b = 16w1;
        }
        if (h.eth_hdr.index > 32w5) {
            h.hu.h2.setValid();
            h.hu.h2.b = 16w10;
        } else {
            h.hu.h1.setValid();
            h.hu.h1.a = 8w20;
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
        pkt.emit<HU1>(h.hu);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
