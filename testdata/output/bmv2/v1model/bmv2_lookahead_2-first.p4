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
    state start {
        pkt.extract<h_t>(hdr.h);
        transition h;
    }
    state h {
        hdr.h.setValid();
        hdr.h.f1 = pkt.lookahead<bit<32>>();
        pkt.advance(32w40);
        hdr.h.f2 = pkt.lookahead<bit<32>>();
        pkt.advance((hdr.h.f2 & 32w8) + 32w40);
        transition accept;
    }
}

control SwitchIngress(inout headers_t hdr, inout user_metadata_t md, inout standard_metadata_t ig_intr_md) {
    apply {
        if (ig_intr_md.parser_error == error.PacketTooShort) {
            hdr.h.f1 = 32w0xffffffff;
        }
        if (ig_intr_md.packet_length == 32w12) {
            hdr.h.f2 = 32w12;
        } else if (ig_intr_md.packet_length == 32w17) {
            hdr.h.f2 = 32w17;
        } else if (ig_intr_md.packet_length == 32w19) {
            hdr.h.f2 = 32w19;
        }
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
        pkt.emit<headers_t>(h);
    }
}

V1Switch<headers_t, user_metadata_t>(InParser(), vrfy(), SwitchIngress(), SwitchEgress(), update(), deparser()) main;
