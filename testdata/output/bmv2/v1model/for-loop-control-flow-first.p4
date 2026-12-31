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
    action loops() {
        h.h.zero = 8w1;
        for (h.h.index = h.h.n | 8w1; h.h.index == 8w0; h.h.index = h.h.index + 8w1) {
            h.h.zero = 8w2;
        }
        h.h.skipped = 8w0;
        for (bit<8> i = 8w0; i < h.h.n & 8w7; i = i + 8w1) {
            if (i == 8w2) {
                continue;
            }
            h.h.skipped = h.h.skipped + 8w1;
        }
        h.h.nested = 8w0;
        for (bit<8> i = 8w0; i < h.h.n & 8w3; i = i + 8w1) {
            for (bit<8> j = 8w0; j < h.h.n & 8w4; j = j + 8w1) {
                if (j == i) {
                    break;
                }
                h.h.nested = h.h.nested + 8w1;
            }
            h.h.nested = h.h.nested + 8w16;
        }
        h.h.wrapped = 8w0;
        for (bit<3> i = 3w0; i < 3w7; i = i + 3w3) {
            h.h.wrapped = h.h.wrapped + 8w1;
        }
        h.h.kept = 8w0;
        h.h.unknown_bound = 8w0;
        for (bit<8> i = 8w0; i < h.u.x; i = i + 8w1) {
            h.h.unknown_bound = h.h.unknown_bound + 8w1;
        }
        h.h.unknown_break = 8w0;
        for (bit<8> i = 8w0; i < h.h.n & 8w3; i = i + 8w1) {
            if (h.u.x == i) {
                break;
            }
            h.h.unknown_break = h.h.unknown_break + 8w1;
        }
        h.h.kept = h.h.kept + 8w1;
    }
    apply {
        loops();
        sm.egress_spec = 9w0;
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
