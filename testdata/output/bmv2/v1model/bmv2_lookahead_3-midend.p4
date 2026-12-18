#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header h_t {
    bit<32> f1;
    bit<32> f2;
}

struct headers_t {
    h_t h;
}

struct user_metadata_t {
}

parser InParser(packet_in pkt, out headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    bit<64> tmp;
    state start {
        pkt.extract<h_t>(hdr.h);
        hdr.h.setValid();
        tmp = pkt.lookahead<bit<64>>();
        hdr.h.setValid();
        hdr.h.f1 = tmp[63:32];
        hdr.h.f2 = tmp[31:0];
        pkt.advance(32w40);
        transition accept;
    }
}

control SwitchIngress(inout headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    apply {
    }
}

control SwitchEgress(inout headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    apply {
    }
}

control vrfy(inout headers_t h, inout user_metadata_t meta) {
    apply {
    }
}

control update(inout headers_t h, inout user_metadata_t m) {
    apply {
    }
}

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit<h_t>(h.h);
    }
}

V1Switch<headers_t, user_metadata_t>(InParser(), vrfy(), SwitchIngress(), SwitchEgress(), update(), deparser()) main;
