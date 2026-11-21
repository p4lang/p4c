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
    bit<17> f0;
    bit<15> f1;
    bit<14> f2;
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_hash_6l44() {
        h.h.setValid();
        hash<bit<32>, bit<16>, tuple_0, bit<16>>(h.h.e, HashAlgorithm.csum16, 16w0, (tuple_0){f0 = 17w1,f1 = 15w1,f2 = 14w1}, 16w65535);
    }
    @hidden table tbl_bmv2_hash_6l44 {
        actions = {
            bmv2_hash_6l44();
        }
        const default_action = bmv2_hash_6l44();
    }
    apply {
        tbl_bmv2_hash_6l44.apply();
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
