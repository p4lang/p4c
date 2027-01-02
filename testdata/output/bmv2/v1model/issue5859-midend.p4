#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header Kind {
    bit<8> kind;
}

header Result {
    bit<8> code;
}

header Byte {
    bit<8> x;
}

header Var {
    varbit<16> data;
}

struct Headers {
    Kind    k;
    Result  r;
    Byte    b;
    Var     v;
    Byte[1] stack;
}

struct Meta {
}

parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        packet.extract<Kind>(h.k);
        h.r.setValid();
        transition select(h.k.kind) {
            8w1: fixed_extract;
            8w2: varbit_extract;
            8w3: skip;
            8w4: peek;
            8w5: check;
            8w6: stack_next;
            8w7: sub_parser;
            default: accept;
        }
    }
    state fixed_extract {
        h.r.code = 8w1;
        packet.extract<Byte>(h.b);
        h.r.code = 8w0xff;
        transition accept;
    }
    state varbit_extract {
        h.r.code = 8w2;
        packet.extract<Var>(h.v, 32w16);
        h.r.code = 8w0xff;
        transition accept;
    }
    state skip {
        h.r.code = 8w3;
        packet.advance(32w16);
        h.r.code = 8w0xff;
        transition accept;
    }
    state peek {
        h.r.code = 8w4;
        h.r.code = packet.lookahead<bit<8>>();
        transition accept;
    }
    state check {
        packet.extract<Byte>(h.b);
        h.r.code = 8w5;
        verify(h.b.x == 8w0, error.NoMatch);
        h.r.code = 8w0xff;
        transition accept;
    }
    state stack_next {
        packet.extract<Byte>(h.stack.next);
        h.r.code = 8w6;
        packet.extract<Byte>(h.stack.next);
        h.r.code = 8w0xff;
        transition accept;
    }
    state sub_parser {
        h.r.code = 8w7;
        h.b.setInvalid();
        packet.extract<Byte>(h.b);
        h.r.code = 8w0xff;
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action issue5859l104() {
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_issue5859l104 {
        actions = {
            issue5859l104();
        }
        const default_action = issue5859l104();
    }
    apply {
        tbl_issue5859l104.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control Verify(inout Headers h, inout Meta m) {
    apply {
    }
}

control Update(inout Headers h, inout Meta m) {
    apply {
    }
}

control D(packet_out packet, in Headers h) {
    apply {
        packet.emit<Result>(h.r);
    }
}

V1Switch<Headers, Meta>(P(), Verify(), I(), E(), Update(), D()) main;
