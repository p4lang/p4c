#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<32> a;
}

struct headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        transition parse_hdrs;
    }
    state parse_hdrs {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        h.eth_hdr.src_addr = 48w0xaaaaaaaaaaaa;
        h.eth_hdr.dst_addr = 48w0xffffffffffff;
        h.eth_hdr.eth_type = 16w0xbbbb;
        h.h.a = 32w0xeeee;
        hash<bit<32>, bit<16>, tuple<bit<48>, bit<48>, bit<16>>, bit<16>>(h.h.a, HashAlgorithm.csum16, 16w0, { h.eth_hdr.dst_addr, h.eth_hdr.src_addr, h.eth_hdr.eth_type }, 16w65535);
        if (h.h.a == 32w0x4444) {
            h.eth_hdr.eth_type = 16w0xbbbb;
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
