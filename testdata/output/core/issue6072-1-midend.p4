#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

struct Headers {
}

struct Meta {
    bit<9> a;
    bit<8> b;
}

parser P(packet_in pkt, out Headers hdr, inout Meta meta, inout standard_metadata_t sm) {
    state start {
        meta.a = 9w37;
        meta.b = 8w19;
        transition accept;
    }
}

control Verify(inout Headers hdr, inout Meta meta) {
    apply {
    }
}

control Compute(inout Headers hdr, inout Meta meta) {
    apply {
    }
}

control IngressImpl(inout Headers hdr, inout Meta meta, inout standard_metadata_t sm) {
    apply {
    }
}

control EgressImpl(inout Headers hdr, inout Meta meta, inout standard_metadata_t sm) {
    apply {
    }
}

control DeparserImpl(packet_out pkt, in Headers hdr) {
    apply {
    }
}

V1Switch<Headers, Meta>(P(), Verify(), IngressImpl(), EgressImpl(), Compute(), DeparserImpl()) main;
