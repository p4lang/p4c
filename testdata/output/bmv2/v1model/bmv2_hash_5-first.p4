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
    bit<32> b;
    bit<32> c;
    bit<32> d;
    bit<32> e;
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
        h.h.setValid();
        hash<bit<32>, bit<16>, tuple<bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>>, bit<16>>(h.h.a, HashAlgorithm.csum16, 16w0, { 8w0x45, 8w0x0, 8w0x0, 8w0x73, 8w0x0, 8w0x0, 8w0x40, 8w0x0, 8w0x40, 8w0x11, 8w0x0, 8w0x0, 8w0xc0, 8w0xa8, 8w0x0, 8w0x1, 8w0xc0, 8w0xa8, 8w0x0, 8w0xc7 }, 16w65535);
        hash<bit<32>, bit<16>, tuple<bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>>, bit<16>>(h.h.b, HashAlgorithm.csum16, 16w0, { 8w0, 8w1, 8w0, 8w1, 8w0, 8w1 }, 16w65535);
        hash<bit<32>, bit<16>, tuple<bit<8>, bit<8>, bit<8>, bit<8>, bit<8>, bit<8>>, bit<16>>(h.h.c, HashAlgorithm.csum16, 16w0, { 8w1, 8w0, 8w1, 8w0, 8w1, 8w0 }, 16w65535);
        hash<bit<32>, bit<16>, tuple<bit<16>, bit<16>, bit<16>>, bit<16>>(h.h.d, HashAlgorithm.csum16, 16w0, { 16w1, 16w1, 16w1 }, 16w65535);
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
