#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header Op {
    bit<7> pad;
    bit<1> index;
}

header Value {
    bit<8> data;
}

struct Headers {
    Op       op;
    Value    value;
    Value[2] stack;
}

struct Meta {
}

parser p(packet_in b, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        b.extract<Op>(h.op);
        b.extract<Value>(h.value);
        b.extract<Value>(h.stack.next);
        b.extract<Value>(h.stack.next);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta m) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<1> hsiVar;
    Value hsVar;
    @name("ingress.tmp") Value tmp_0;
    @hidden action issue3508l45() {
        tmp_0 = h.stack[1w0];
    }
    @hidden action issue3508l45_0() {
        tmp_0 = h.stack[1w1];
    }
    @hidden action issue3508l45_1() {
        tmp_0 = hsVar;
    }
    @hidden action issue3508l45_2() {
        hsiVar = h.op.index;
    }
    @hidden action issue3508l46() {
        h.stack[1w0] = h.value;
    }
    @hidden action issue3508l46_0() {
        h.stack[1w1] = h.value;
    }
    @hidden action issue3508l46_1() {
        hsiVar = h.op.index;
    }
    @hidden action issue3508l47() {
        h.value = tmp_0;
    }
    @hidden table tbl_issue3508l45 {
        actions = {
            issue3508l45_2();
        }
        const default_action = issue3508l45_2();
    }
    @hidden table tbl_issue3508l45_0 {
        actions = {
            issue3508l45();
        }
        const default_action = issue3508l45();
    }
    @hidden table tbl_issue3508l45_1 {
        actions = {
            issue3508l45_0();
        }
        const default_action = issue3508l45_0();
    }
    @hidden table tbl_issue3508l45_2 {
        actions = {
            issue3508l45_1();
        }
        const default_action = issue3508l45_1();
    }
    @hidden table tbl_issue3508l46 {
        actions = {
            issue3508l46_1();
        }
        const default_action = issue3508l46_1();
    }
    @hidden table tbl_issue3508l46_0 {
        actions = {
            issue3508l46();
        }
        const default_action = issue3508l46();
    }
    @hidden table tbl_issue3508l46_1 {
        actions = {
            issue3508l46_0();
        }
        const default_action = issue3508l46_0();
    }
    @hidden table tbl_issue3508l47 {
        actions = {
            issue3508l47();
        }
        const default_action = issue3508l47();
    }
    apply {
        tbl_issue3508l45.apply();
        if (hsiVar == 1w0) {
            tbl_issue3508l45_0.apply();
        } else if (hsiVar == 1w1) {
            tbl_issue3508l45_1.apply();
        } else if (hsiVar >= 1w1) {
            tbl_issue3508l45_2.apply();
        }
        tbl_issue3508l46.apply();
        if (hsiVar == 1w0) {
            tbl_issue3508l46_0.apply();
        } else if (hsiVar == 1w1) {
            tbl_issue3508l46_1.apply();
        }
        tbl_issue3508l47.apply();
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out b, in Headers h) {
    apply {
        b.emit<Op>(h.op);
        b.emit<Value>(h.value);
        b.emit<Value>(h.stack[0]);
        b.emit<Value>(h.stack[1]);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
