#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
    bit<32> index;
}

header H {
    bit<32> a;
}

struct headers {
    ethernet_t[3] eth_hdr;
    H             h;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr[0]);
        pkt.extract<ethernet_t>(hdr.eth_hdr[1]);
        pkt.extract<ethernet_t>(hdr.eth_hdr[2]);
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<32> hsiVar;
    @hidden action bmv2_hs1l45() {
        h.eth_hdr[32w0].index = 32w1;
    }
    @hidden action bmv2_hs1l45_0() {
        h.eth_hdr[32w1].index = 32w1;
    }
    @hidden action bmv2_hs1l45_1() {
        h.eth_hdr[32w2].index = 32w1;
    }
    @hidden action bmv2_hs1l44() {
        hsiVar = h.h.a;
    }
    @hidden table tbl_bmv2_hs1l44 {
        actions = {
            bmv2_hs1l44();
        }
        const default_action = bmv2_hs1l44();
    }
    @hidden table tbl_bmv2_hs1l45 {
        actions = {
            bmv2_hs1l45();
        }
        const default_action = bmv2_hs1l45();
    }
    @hidden table tbl_bmv2_hs1l45_0 {
        actions = {
            bmv2_hs1l45_0();
        }
        const default_action = bmv2_hs1l45_0();
    }
    @hidden table tbl_bmv2_hs1l45_1 {
        actions = {
            bmv2_hs1l45_1();
        }
        const default_action = bmv2_hs1l45_1();
    }
    apply {
        tbl_bmv2_hs1l44.apply();
        if (hsiVar == 32w0 && h.eth_hdr[32w0].index > 32w10) {
            tbl_bmv2_hs1l45.apply();
        } else if (hsiVar == 32w1 && h.eth_hdr[32w1].index > 32w10) {
            tbl_bmv2_hs1l45_0.apply();
        } else if (hsiVar == 32w2 && h.eth_hdr[32w2].index > 32w10) {
            tbl_bmv2_hs1l45_1.apply();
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
        pkt.emit<ethernet_t>(h.eth_hdr[0]);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
