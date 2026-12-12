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
    @name("ingress.MyAction3") action MyAction3_1() {
        h.h.a1 = 8w2;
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
    @name("ingress.MyAction7") action MyAction7() {
        h.h.b = 8w7;
    }
    @name("ingress.MyAction8") action MyAction8() {
        h.h.b = 8w8;
    }
    @name("ingress.MyAction9") action MyAction9() {
        h.h.b = 8w9;
    }
    @name("ingress.MyAction10") action MyAction10() {
        h.h.b = 8w10;
    }
    @name("ingress.MyAction11") action MyAction11() {
        h.h.b = 8w11;
    }
    @name("ingress.MyAction12") action MyAction12() {
        h.h.b = 8w12;
    }
    @name("ingress.MyAction13") action MyAction13() {
        h.h.b = 8w13;
    }
    @name("ingress.MyAction14") action MyAction14() {
        h.h.b = 8w14;
    }
    @name("ingress.MyAction15") action MyAction15() {
        h.h.b = 8w15;
    }
    @name("ingress.MyAction16") action MyAction16() {
        h.h.b = 8w16;
    }
    @name("ingress.MyAction17") action MyAction17() {
        h.h.b = 8w17;
    }
    @name("ingress.MyAction18") action MyAction18() {
        h.h.b = 8w18;
    }
    @name("ingress.MyAction19") action MyAction19() {
        h.h.b = 8w19;
    }
    @name("ingress.MyAction20") action MyAction20() {
        h.h.b = 8w20;
    }
    @name("ingress.hit_table") table hit_table_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            NoAction_1();
            MyAction1();
            MyAction2();
            MyAction4();
            MyAction5();
            MyAction6();
            MyAction7();
            MyAction8();
            MyAction9();
            MyAction10();
            MyAction11();
            MyAction12();
            MyAction13();
            MyAction14();
            MyAction15();
            MyAction16();
            MyAction17();
            MyAction18();
            MyAction19();
            MyAction20();
        }
        const entries = {
                        8w1 : MyAction1();
                        8w2 : MyAction2();
                        8w4 : MyAction4();
                        8w5 : MyAction5();
                        8w6 : MyAction6();
                        8w7 : MyAction7();
                        8w8 : MyAction8();
                        8w9 : MyAction9();
                        8w10 : MyAction10();
                        8w11 : MyAction11();
                        8w12 : MyAction12();
                        8w13 : MyAction13();
                        8w14 : MyAction14();
                        8w15 : MyAction15();
                        8w16 : MyAction16();
                        8w17 : MyAction17();
                        8w18 : MyAction18();
                        8w19 : MyAction19();
                        8w20 : MyAction20();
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
    @hidden table tbl_MyAction3_0 {
        actions = {
            MyAction3_1();
        }
        const default_action = MyAction3_1();
    }
    apply {
        if (hit_table_0.apply().hit) {
            tbl_MyAction3.apply();
        } else {
            tbl_MyAction3_0.apply();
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
