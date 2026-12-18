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
        h.h.a1 = 8w1;
    }
    @name("ingress.MyAction4") action MyAction4() {
        h.h.a1 = 8w2;
    }
    @name("ingress.MyAction5") action MyAction5() {
        h.h.a1 = 8w3;
    }
    @name("ingress.exact_table") table exact_table_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            NoAction_1();
            MyAction1();
            MyAction2();
        }
        const entries = {
                        8w1 : MyAction1();
                        8w2 : MyAction2();
        }
        size = 1024;
        default_action = NoAction_1();
    }
    @hidden table tbl_MyAction3 {
        actions = {
            MyAction3();
        }
        const default_action = MyAction3();
    }
    @hidden table tbl_MyAction4 {
        actions = {
            MyAction4();
        }
        const default_action = MyAction4();
    }
    @hidden table tbl_MyAction5 {
        actions = {
            MyAction5();
        }
        const default_action = MyAction5();
    }
    apply {
        switch (exact_table_0.apply().action_run) {
            MyAction1: {
                tbl_MyAction3.apply();
            }
            MyAction2: {
                tbl_MyAction4.apply();
            }
            NoAction_1: {
                tbl_MyAction5.apply();
            }
        }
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
