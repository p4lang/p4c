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
    bit<8> c;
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
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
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
    @name("ingress.MyAction4") action MyAction4() {
        h.h.b = 8w4;
    }
    @name("ingress.MyAction5") action MyAction5() {
        h.h.b = 8w5;
    }
    @name("ingress.MyAction6") action MyAction6() {
        h.h.b = 8w6;
    }
    @name("ingress.table1") table table1_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            NoAction_1();
            MyAction3();
            MyAction4();
        }
        const entries = {
                        8w3 : MyAction3();
                        8w4 : MyAction4();
        }
        size = 1024;
        default_action = NoAction_1();
    }
    @name("ingress.table2") table table2_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            NoAction_2();
            MyAction5();
            MyAction6();
        }
        const entries = {
                        8w5 : MyAction5();
                        8w6 : MyAction6();
        }
        size = 1024;
        default_action = NoAction_2();
    }
    @hidden table tbl_MyAction1 {
        actions = {
            MyAction1();
        }
        const default_action = MyAction1();
    }
    @hidden table tbl_MyAction2 {
        actions = {
            MyAction2();
        }
        const default_action = MyAction2();
    }
    apply {
        if (h.h.b == 8w0) {
            tbl_MyAction1.apply();
        } else {
            tbl_MyAction2.apply();
        }
        if (h.h.c > 8w0) {
            table1_0.apply();
        } else {
            table2_0.apply();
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
