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
    apply {
        if (h.a[0].x == 8w0) {
            h.a[0].setValid();
        }
        h.a[1].setValid();
        h.a[1].x = 8w7;
        h.a[3].setValid();
        h.a[3].x = 8w9;
        h.a.push_front(1);
        h.r.push_vacated = (h.a[0].isValid() ? 8w1 : 8w2);
        h.r.push_unknown = (h.a[1].isValid() ? 8w1 : 8w2);
        h.r.push_valid = (h.a[2].isValid() ? h.a[2].x : 8w2);
        h.r.push_invalid = (h.a[3].isValid() ? 8w1 : 8w2);
        if (h.b[3].x != 8w0) {
            h.b[3].setValid();
        }
        h.b[2].setValid();
        h.b[2].x = 8w7;
        h.b[0].setValid();
        h.b[0].x = 8w9;
        h.b.pop_front(1);
        h.r.pop_invalid = (h.b[0].isValid() ? 8w1 : 8w2);
        h.r.pop_valid = (h.b[1].isValid() ? h.b[1].x : 8w2);
        h.r.pop_unknown = (h.b[2].isValid() ? 8w1 : 8w2);
        h.r.pop_vacated = (h.b[3].isValid() ? 8w1 : 8w2);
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
