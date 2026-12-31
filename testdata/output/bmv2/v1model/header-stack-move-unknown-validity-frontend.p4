#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> x;
}

header Result {
    bit<8> push_unknown;
    bit<8> push_vacated;
    bit<8> push_valid;
    bit<8> push_invalid;
    bit<8> pop_unknown;
    bit<8> pop_vacated;
    bit<8> pop_valid;
    bit<8> pop_invalid;
}

struct Headers {
    Result r;
    H[4]   a;
    H[4]   b;
}

struct Meta {
}

parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract<Result>(h.r);
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @name("I.tmp") bit<8> tmp;
    @name("I.tmp_0") bit<8> tmp_0;
    @name("I.tmp_1") bit<8> tmp_1;
    @name("I.tmp_2") bit<8> tmp_2;
    @name("I.tmp_3") bit<8> tmp_3;
    @name("I.tmp_4") bit<8> tmp_4;
    @name("I.tmp_5") bit<8> tmp_5;
    @name("I.tmp_6") bit<8> tmp_6;
    apply {
        if (h.a[0].x == 8w0) {
            h.a[0].setValid();
        }
        h.a[1].setValid();
        h.a[1].x = 8w7;
        h.a[3].setValid();
        h.a[3].x = 8w9;
        h.a.push_front(1);
        if (h.a[0].isValid()) {
            tmp = 8w1;
        } else {
            tmp = 8w2;
        }
        h.r.push_vacated = tmp;
        if (h.a[1].isValid()) {
            tmp_0 = 8w1;
        } else {
            tmp_0 = 8w2;
        }
        h.r.push_unknown = tmp_0;
        if (h.a[2].isValid()) {
            tmp_1 = h.a[2].x;
        } else {
            tmp_1 = 8w2;
        }
        h.r.push_valid = tmp_1;
        if (h.a[3].isValid()) {
            tmp_2 = 8w1;
        } else {
            tmp_2 = 8w2;
        }
        h.r.push_invalid = tmp_2;
        if (h.b[3].x != 8w0) {
            h.b[3].setValid();
        }
        h.b[2].setValid();
        h.b[2].x = 8w7;
        h.b[0].setValid();
        h.b[0].x = 8w9;
        h.b.pop_front(1);
        if (h.b[0].isValid()) {
            tmp_3 = 8w1;
        } else {
            tmp_3 = 8w2;
        }
        h.r.pop_invalid = tmp_3;
        if (h.b[1].isValid()) {
            tmp_4 = h.b[1].x;
        } else {
            tmp_4 = 8w2;
        }
        h.r.pop_valid = tmp_4;
        if (h.b[2].isValid()) {
            tmp_5 = 8w1;
        } else {
            tmp_5 = 8w2;
        }
        h.r.pop_unknown = tmp_5;
        if (h.b[3].isValid()) {
            tmp_6 = 8w1;
        } else {
            tmp_6 = 8w2;
        }
        h.r.pop_vacated = tmp_6;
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
        p.emit<Result>(h.r);
    }
}

V1Switch<Headers, Meta>(P(), V(), I(), E(), U(), D()) main;
