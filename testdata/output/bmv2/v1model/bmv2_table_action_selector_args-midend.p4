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

struct Headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
    bit<32> hash1;
    bit<16> d_port;
    bit<16> s_port;
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<ethernet_t>(h.eth_hdr);
        pkt.extract<H>(h.h);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.MyAction1") action MyAction1(@name("val") bit<8> val) {
        h.h.b = val;
    }
    @name("ingress.selector_table") table selector_table_0 {
        key = {
            h.h.a             : lpm @name("dst_prefix");
            h.eth_hdr.src_addr: selector @name("h.eth_hdr.src_addr");
            h.eth_hdr.dst_addr: selector @name("h.eth_hdr.dst_addr");
            m.d_port          : selector @name("m.d_port");
            m.s_port          : selector @name("m.s_port");
        }
        actions = {
            MyAction1();
            @defaultonly NoAction_1();
        }
        @name("hashed_selector") implementation = action_selector(HashAlgorithm.crc16, 32w1024, 32w16);
        size = 1024;
        default_action = NoAction_1();
    }
    apply {
        selector_table_0.apply();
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
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
