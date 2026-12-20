#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> kind;
    int<8> code;
}

struct Headers {
    H h;
}

struct Meta {
}

parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract<H>(h.h);
        transition select(h.h.kind, h.h.code) {
            (8w1, -8s1): hit;
            default: accept;
        }
    }
    state hit {
        h.h.kind = 8w2;
        transition accept;
    }
}

control V(inout Headers h, inout Meta m) {
    apply {
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action signedparserselectbmv2l30() {
        sm.egress_spec = 9w1;
    }
    @hidden table tbl_signedparserselectbmv2l30 {
        actions = {
            signedparserselectbmv2l30();
        }
        const default_action = signedparserselectbmv2l30();
    }
    apply {
        tbl_signedparserselectbmv2l30.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control D(packet_out p, in Headers h) {
    apply {
        p.emit<H>(h.h);
    }
}

V1Switch<Headers, Meta>(P(), V(), I(), E(), V(), D()) main;
