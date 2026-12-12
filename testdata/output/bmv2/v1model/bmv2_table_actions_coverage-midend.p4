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
    @name("ingress.t0_a0") action t0_a0() {
    }
    @name("ingress.t0_a1") action t0_a1() {
    }
    @name("ingress.t0_a2") action t0_a2() {
        h.h.a = 8w4;
    }
    @name("ingress.t0") table t0_0 {
        actions = {
            t0_a0();
            t0_a1();
            t0_a2();
        }
        size = 8;
        default_action = t0_a0();
    }
    @name("ingress.t1_a0") action t1_a0() {
    }
    @name("ingress.t1_a1") action t1_a1() {
    }
    @name("ingress.t1_a2") action t1_a2() {
        h.h.a = h.h.a + 8w7;
    }
    @name("ingress.t1") table t1_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            t1_a0();
            t1_a1();
            t1_a2();
        }
        size = 8;
        const default_action = t1_a1();
    }
    @name("ingress.t2_a0") action t2_a0() {
    }
    @name("ingress.t2_a1") action t2_a1() {
    }
    @name("ingress.t2_a2") action t2_a2() {
        h.h.a = h.h.a + 8w13;
    }
    @name("ingress.t2") table t2_0 {
        key = {
            h.h.a: exact @name("h.h.a");
        }
        actions = {
            t2_a0();
            t2_a1();
            t2_a2();
            @defaultonly NoAction_1();
        }
        size = 8;
        const entries = {
                        8w0 : t2_a2();
                        8w1 : t2_a2();
                        8w2 : t2_a0();
                        8w3 : t2_a1();
        }
        default_action = NoAction_1();
    }
    @name("ingress.free_a0") action free_a0() {
    }
    @name("ingress.free_a1") action free_a1() {
    }
    @name("ingress.free_a2") action free_a2() {
        h.h.a = h.h.a + 8w11;
    }
    @hidden table tbl_free_a0 {
        actions = {
            free_a0();
        }
        const default_action = free_a0();
    }
    @hidden table tbl_free_a1 {
        actions = {
            free_a1();
        }
        const default_action = free_a1();
    }
    @hidden table tbl_free_a2 {
        actions = {
            free_a2();
        }
        const default_action = free_a2();
    }
    apply {
        if (h.h.isValid()) {
            t0_0.apply();
            t1_0.apply();
            t2_0.apply();
            if (h.h.a > 8w8) {
                tbl_free_a0.apply();
            } else if (h.h.b > 8w8) {
                tbl_free_a1.apply();
            } else {
                tbl_free_a2.apply();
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
