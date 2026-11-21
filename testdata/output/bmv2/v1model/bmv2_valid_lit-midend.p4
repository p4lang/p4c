#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header h0_t {
    bit<32> f0;
    bit<32> f1;
}

struct headers {
    ethernet_t eth_hdr;
    h0_t       h0;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    h0_t ih;
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        pkt.extract<h0_t>(hdr.h0);
        transition select(hdr.h0.f0) {
            32w0: invalidate;
            default: accept;
        }
    }
    state invalidate {
        ih.setInvalid();
        hdr.h0 = ih;
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    h0_t ih_0;
    ethernet_t ih_1;
    @name("ingress.a") bit<32> a_0;
    @hidden action bmv2_valid_lit44() {
        a_0 = 32w1;
    }
    @hidden action bmv2_valid_lit41() {
        ih_0.setInvalid();
        ih_1.setInvalid();
        a_0 = 32w0;
    }
    @hidden action bmv2_valid_lit46() {
        a_0 = a_0 | 32w2;
    }
    @hidden action bmv2_valid_lit47() {
        h.eth_hdr = ih_1;
        h.h0.setValid();
        h.h0.f0 = a_0;
    }
    @hidden table tbl_bmv2_valid_lit41 {
        actions = {
            bmv2_valid_lit41();
        }
        const default_action = bmv2_valid_lit41();
    }
    @hidden table tbl_bmv2_valid_lit44 {
        actions = {
            bmv2_valid_lit44();
        }
        const default_action = bmv2_valid_lit44();
    }
    @hidden table tbl_bmv2_valid_lit46 {
        actions = {
            bmv2_valid_lit46();
        }
        const default_action = bmv2_valid_lit46();
    }
    @hidden table tbl_bmv2_valid_lit47 {
        actions = {
            bmv2_valid_lit47();
        }
        const default_action = bmv2_valid_lit47();
    }
    apply {
        tbl_bmv2_valid_lit41.apply();
        if (h.eth_hdr.isValid()) {
            tbl_bmv2_valid_lit44.apply();
        }
        if (!h.h0.isValid() && !ih_0.isValid() || h.h0.isValid() && ih_0.isValid() && h.h0.f0 == ih_0.f0 && h.h0.f1 == ih_0.f1) {
            tbl_bmv2_valid_lit46.apply();
        }
        tbl_bmv2_valid_lit47.apply();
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
        pkt.emit<h0_t>(h.h0);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
