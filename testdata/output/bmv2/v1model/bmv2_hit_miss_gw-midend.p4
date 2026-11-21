#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header data_t {
    bit<8>  c1;
    bit<8>  c2;
    bit<8>  c3;
    bit<32> r1;
    bit<32> r2;
    bit<32> r3;
    bit<8>  b1;
    bit<8>  b2;
    bit<8>  b3;
    bit<8>  b4;
    bit<8>  b5;
    bit<8>  b6;
}

struct Headers {
    data_t data;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<data_t>(h.data);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers hdr, inout Meta m, inout standard_metadata_t s) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.noop") action noop() {
    }
    @name("ingress.noop") action noop_1() {
    }
    @name("ingress.noop") action noop_2() {
    }
    @name("ingress.setb1") action setb1(@name("b1") bit<8> b1_1) {
        hdr.data.b1 = b1_1;
    }
    @name("ingress.setb2") action setb2(@name("b2") bit<8> b2_1) {
        hdr.data.b2 = b2_1;
    }
    @name("ingress.setb3") action setb3(@name("b3") bit<8> b3_1) {
        hdr.data.b3 = b3_1;
    }
    @name("ingress.t1") table t1_0 {
        key = {
            hdr.data.r1: exact @name("hdr.data.r1");
        }
        actions = {
            setb1();
            noop();
        }
        size = 1024;
        const default_action = noop();
    }
    @name("ingress.t2") table t2_0 {
        key = {
            hdr.data.r2: exact @name("hdr.data.r2");
        }
        actions = {
            setb2();
            noop_1();
        }
        size = 1024;
        const default_action = noop_1();
    }
    @name("ingress.t3") table t3_0 {
        key = {
            hdr.data.b1: exact @name("hdr.data.b1");
            hdr.data.b2: exact @name("hdr.data.b2");
        }
        actions = {
            setb3();
            noop_2();
            @defaultonly NoAction_1();
        }
        size = 1024;
        default_action = NoAction_1();
    }
    apply {
        if (hdr.data.c1 == 8w0) {
            if (t1_0.apply().hit) {
                ;
            } else {
                t2_0.apply();
            }
            t3_0.apply();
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
        pkt.emit<data_t>(h.data);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
