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
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

struct tuple_0 {
    bit<8> f0;
    bit<8> f1;
    bit<8> f2;
    bit<8> f3;
    bit<8> f4;
    bit<8> f5;
    bit<8> f6;
    bit<8> f7;
    bit<8> f8;
    bit<8> f9;
    bit<8> f10;
    bit<8> f11;
    bit<8> f12;
    bit<8> f13;
    bit<8> f14;
    bit<8> f15;
    bit<8> f16;
    bit<8> f17;
    bit<8> f18;
    bit<8> f19;
}

struct tuple_1 {
    bit<8> f0;
    bit<8> f1;
    bit<8> f2;
    bit<8> f3;
    bit<8> f4;
    bit<8> f5;
}

struct tuple_2 {
    bit<16> f0;
    bit<16> f1;
    bit<16> f2;
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_hash_5l44() {
        h.h.setValid();
        hash<bit<32>, bit<16>, tuple_0, bit<16>>(h.h.a, HashAlgorithm.csum16, 16w0, (tuple_0){f0 = 8w0x45,f1 = 8w0x0,f2 = 8w0x0,f3 = 8w0x73,f4 = 8w0x0,f5 = 8w0x0,f6 = 8w0x40,f7 = 8w0x0,f8 = 8w0x40,f9 = 8w0x11,f10 = 8w0x0,f11 = 8w0x0,f12 = 8w0xc0,f13 = 8w0xa8,f14 = 8w0x0,f15 = 8w0x1,f16 = 8w0xc0,f17 = 8w0xa8,f18 = 8w0x0,f19 = 8w0xc7}, 16w65535);
        hash<bit<32>, bit<16>, tuple_1, bit<16>>(h.h.b, HashAlgorithm.csum16, 16w0, (tuple_1){f0 = 8w0,f1 = 8w1,f2 = 8w0,f3 = 8w1,f4 = 8w0,f5 = 8w1}, 16w65535);
        hash<bit<32>, bit<16>, tuple_1, bit<16>>(h.h.c, HashAlgorithm.csum16, 16w0, (tuple_1){f0 = 8w1,f1 = 8w0,f2 = 8w1,f3 = 8w0,f4 = 8w1,f5 = 8w0}, 16w65535);
        hash<bit<32>, bit<16>, tuple_2, bit<16>>(h.h.d, HashAlgorithm.csum16, 16w0, (tuple_2){f0 = 16w1,f1 = 16w1,f2 = 16w1}, 16w65535);
    }
    @hidden table tbl_bmv2_hash_5l44 {
        actions = {
            bmv2_hash_5l44();
        }
        const default_action = bmv2_hash_5l44();
    }
    apply {
        tbl_bmv2_hash_5l44.apply();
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
