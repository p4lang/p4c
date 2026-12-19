#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<32> data;
    bit<4>  idx;
    bit<7>  sh;
    bit<5>  pad;
    bit<16> out1;
    bit<16> out2;
    bit<16> out3;
}

struct Headers {
    H h;
}

struct Meta {
}

parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        packet.extract<H>(h.h);
        transition accept;
    }
}

control Verify(inout Headers h, inout Meta m) {
    apply {
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action strengthreductionplussliceshr37() {
        h.h.out1 = h.h.data[(bit<8>)h.h.idx + (bit<8>)h.h.sh+:16];
        h.h.out2 = h.h.data[h.h.idx+:16];
        h.h.out3 = h.h.data[(bit<8>)h.h.sh + 8w10+:16];
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_strengthreductionplussliceshr37 {
        actions = {
            strengthreductionplussliceshr37();
        }
        const default_action = strengthreductionplussliceshr37();
    }
    apply {
        tbl_strengthreductionplussliceshr37.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control Update(inout Headers h, inout Meta m) {
    apply {
    }
}

control D(packet_out packet, in Headers h) {
    apply {
        packet.emit<H>(h.h);
    }
}

V1Switch<Headers, Meta>(P(), Verify(), I(), E(), Update(), D()) main;
