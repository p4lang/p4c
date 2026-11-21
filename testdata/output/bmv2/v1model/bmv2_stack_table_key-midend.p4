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

header vlan_tag_h {
    bit<3>  pcp;
    bit<1>  cfi;
    bit<12> vid;
    bit<16> ether_type;
}

struct Headers {
    ethernet_t    eth_hdr;
    H             h;
    vlan_tag_h[2] vlan_tag;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<ethernet_t>(h.eth_hdr);
        pkt.extract<H>(h.h);
        pkt.extract<vlan_tag_h>(h.vlan_tag[0]);
        pkt.extract<vlan_tag_h>(h.vlan_tag[1]);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @name("ingress.MyAction1") action MyAction1() {
        h.h.b = 8w1;
    }
    @name("ingress.vlan_stg") table vlan_stg_0 {
        key = {
            h.vlan_tag[0].vid: exact @name("h.vlan_tag[0].vid");
        }
        actions = {
            MyAction1();
        }
        const default_action = MyAction1();
    }
    apply {
        vlan_stg_0.apply();
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h);
        pkt.emit<vlan_tag_h>(h.vlan_tag[0]);
        pkt.emit<vlan_tag_h>(h.vlan_tag[1]);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
