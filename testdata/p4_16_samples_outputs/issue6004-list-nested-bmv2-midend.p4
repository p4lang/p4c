#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> value;
}

struct Headers {
    H hdr1;
    H hdr2;
    H hdr3;
}

struct Metadata {
}

parser TestParser(packet_in packet, out Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    state start {
        packet.extract<H>(hdr.hdr1);
        packet.extract<H>(hdr.hdr2);
        packet.extract<H>(hdr.hdr3);
        transition accept;
    }
}

control TestVerifyChecksum(inout Headers hdr, inout Metadata meta) {
    apply {
    }
}

control TestIngress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    @hidden action issue6004listnestedbmv2l35() {
        sm.egress_spec = 9w1;
    }
    @hidden table tbl_issue6004listnestedbmv2l35 {
        actions = {
            issue6004listnestedbmv2l35();
        }
        const default_action = issue6004listnestedbmv2l35();
    }
    apply {
        tbl_issue6004listnestedbmv2l35.apply();
    }
}

control TestEgress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
    }
}

control TestComputeChecksum(inout Headers hdr, inout Metadata meta) {
    apply {
    }
}

control TestDeparser(packet_out packet, in Headers hdr) {
    apply {
        packet.emit<H>(hdr.hdr1);
        packet.emit<H>(hdr.hdr2);
        packet.emit<H>(hdr.hdr3);
    }
}

V1Switch<Headers, Metadata>(TestParser(), TestVerifyChecksum(), TestIngress(), TestEgress(), TestComputeChecksum(), TestDeparser()) main;
