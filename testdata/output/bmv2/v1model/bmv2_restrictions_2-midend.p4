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
    @name("ingress.switch_var") bit<8> switch_var_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @name("ingress.MyAction1") action MyAction1(@refers_to(table_1 , h . h . a) @name("input_val") bit<8> input_val) {
        h.h.b = input_val;
        switch_var_0 = 8w1;
    }
    @name("ingress.MyAction1") action MyAction1_1(@refers_to(table_1 , h . h . a) @name("input_val") bit<8> input_val_1) {
        h.h.b = input_val_1;
    }
    @name("ingress.table_1") table table_0 {
        key = {
            h.h.a: exact @refers_to(table_2 , h . h . b) @name("h.h.a");
        }
        actions = {
            NoAction_1();
            MyAction1();
        }
        size = 1024;
        default_action = NoAction_1();
    }
    @name("ingress.table_2") table table_3 {
        key = {
            h.h.b: exact @name("h.h.b");
        }
        actions = {
            NoAction_2();
            MyAction1_1();
        }
        size = 1024;
        default_action = NoAction_2();
    }
    @hidden action bmv2_restrictions_2l45() {
        switch_var_0 = 8w0;
    }
    @hidden action bmv2_restrictions_2l84() {
        h.h.b = 8w3;
    }
    @hidden table tbl_bmv2_restrictions_2l45 {
        actions = {
            bmv2_restrictions_2l45();
        }
        const default_action = bmv2_restrictions_2l45();
    }
    @hidden table tbl_bmv2_restrictions_2l84 {
        actions = {
            bmv2_restrictions_2l84();
        }
        const default_action = bmv2_restrictions_2l84();
    }
    apply {
        tbl_bmv2_restrictions_2l45.apply();
        table_0.apply();
        if (h.h.isValid()) {
            if (switch_var_0 == 8w1 && h.h.b != h.h.a) {
                tbl_bmv2_restrictions_2l84.apply();
            }
        }
        if (h.h.a == 8w2) {
            table_3.apply();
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
