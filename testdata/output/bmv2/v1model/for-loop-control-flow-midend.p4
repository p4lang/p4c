#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> n;
    bit<8> zero;
    bit<8> skipped;
    bit<8> nested;
    bit<8> wrapped;
    bit<8> index;
    bit<8> unknown_bound;
    bit<8> unknown_break;
    bit<8> kept;
}

header Unparsed {
    bit<8> x;
}

struct Headers {
    H        h;
    Unparsed u;
}

struct Meta {
}

parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract<H>(h.h);
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @name("I.i") bit<8> i_0;
    @name("I.i") bit<8> i_1;
    @name("I.j") bit<8> j_0;
    @name("I.i") bit<8> i_3;
    @name("I.i") bit<8> i_4;
    @name("I.loops") action loops() {
        h.h.zero = 8w1;
        for (h.h.index = h.h.n | 8w1; h.h.index == 8w0; h.h.index = h.h.index + 8w1) {
            h.h.zero = 8w2;
        }
        h.h.skipped = 8w0;
        for (i_0 = 8w0; i_0 < h.h.n & 8w7; i_0 = i_0 + 8w1) {
            if (i_0 == 8w2) {
                continue;
            } else {
                h.h.skipped = h.h.skipped + 8w1;
            }
        }
        h.h.nested = 8w0;
        for (i_1 = 8w0; i_1 < h.h.n & 8w3; i_1 = i_1 + 8w1) {
            for (j_0 = 8w0; j_0 < h.h.n & 8w4; j_0 = j_0 + 8w1) {
                if (j_0 == i_1) {
                    break;
                } else {
                    h.h.nested = h.h.nested + 8w1;
                }
            }
            h.h.nested = h.h.nested + 8w16;
        }
        h.h.wrapped = 8w0;
        h.h.wrapped = 8w1;
        h.h.wrapped = 8w2;
        h.h.wrapped = 8w3;
        h.h.wrapped = 8w4;
        h.h.wrapped = 8w5;
        h.h.kept = 8w0;
        h.h.unknown_bound = 8w0;
        for (i_3 = 8w0; i_3 < h.u.x; i_3 = i_3 + 8w1) {
            h.h.unknown_bound = h.h.unknown_bound + 8w1;
        }
        h.h.unknown_break = 8w0;
        for (i_4 = 8w0; i_4 < h.h.n & 8w3; i_4 = i_4 + 8w1) {
            if (h.u.x == i_4) {
                break;
            } else {
                h.h.unknown_break = h.h.unknown_break + 8w1;
            }
        }
        h.h.kept = 8w1;
    }
    @hidden action forloopcontrolflow71() {
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_loops {
        actions = {
            loops();
        }
        const default_action = loops();
    }
    @hidden table tbl_forloopcontrolflow71 {
        actions = {
            forloopcontrolflow71();
        }
        const default_action = forloopcontrolflow71();
    }
    apply {
        tbl_loops.apply();
        tbl_forloopcontrolflow71.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control V(inout Headers h, inout Meta m) {
    apply {
    }
}

control U(inout Headers h, inout Meta m) {
    apply {
    }
}

control D(packet_out p, in Headers h) {
    apply {
        p.emit<H>(h.h);
    }
}

V1Switch<Headers, Meta>(P(), V(), I(), E(), U(), D()) main;
