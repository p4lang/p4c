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
    @name("ingress.table_miss") bool table_miss_0;
    @name("ingress.table_miss") bool table_miss_2;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.MyAction1") action MyAction1() {
        h.h.b = 8w1;
    }
    @name("ingress.MyAction2") action MyAction2() {
        h.h.b = 8w2;
    }
    @name("ingress.MyAction3") action MyAction3() {
        table_miss_0 = true;
        if (table_miss_0) {
            h.h.a1 = 8w1;
        } else {
            h.h.a1 = 8w2;
        }
    }
    @name("ingress.MyAction3") action MyAction3_1() {
        table_miss_2 = false;
        if (table_miss_2) {
            h.h.a1 = 8w1;
        } else {
            h.h.a1 = 8w2;
        }
    }
    @name("ingress.miss_table") table miss_table_0 {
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
    apply {
        if (miss_table_0.apply().miss) {
            MyAction3();
        } else {
            MyAction3_1();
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
        pkt.emit<Headers>(h);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
