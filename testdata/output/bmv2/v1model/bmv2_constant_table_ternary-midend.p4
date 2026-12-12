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
    bit<8> a1;
    bit<8> b;
}

struct Headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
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
    @name("ingress.MyAction1") action MyAction1() {
        h.h.b = 8w1;
    }
    @name("ingress.MyAction2") action MyAction2() {
        h.h.b = 8w2;
    }
    @name("ingress.MyAction3") action MyAction3() {
        h.h.b = 8w3;
    }
    @name("ingress.ternary_table") table ternary_table_0 {
        key = {
            h.h.a : exact @name("h.h.a");
            h.h.a1: ternary @name("h.h.a1");
        }
        actions = {
            NoAction_1();
            MyAction1();
            MyAction2();
            MyAction3();
        }
        const entries = {
                        (8w0x3, 8w0x11 &&& 8w0x0) : MyAction1();
                        (8w0x2, 8w0x81) : MyAction2();
                        (8w0x1, 8w0x11 &&& 8w0xf) : MyAction3();
        }
        size = 1024;
        default_action = NoAction_1();
    }
    apply {
        ternary_table_0.apply();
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
