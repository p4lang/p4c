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
    @name("ingress.tmp") Value tmp_0;
    apply {
        tmp_0 = h.stack[h.op.index];
        h.stack[h.op.index] = h.value;
        h.value = tmp_0;
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out b, in Headers h) {
    apply {
        b.emit<Headers>(h);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
