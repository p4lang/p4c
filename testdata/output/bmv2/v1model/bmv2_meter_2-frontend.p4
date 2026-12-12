#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<8>  color_status;
    bit<8>  color_status_2;
    bit<32> idx;
}

struct headers {
    ethernet_t eth_hdr;
    H          h;
}

enum bit<2> MeterColor {
    GREEN = 2w0,
    YELLOW = 2w1,
    RED = 2w2
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @name("ingress.color") MeterColor color_0;
    @name("ingress.simple_meter") meter(32w1024, MeterType.bytes) simple_meter_0;
    apply {
        simple_meter_0.execute_meter<MeterColor>(32w0, color_0);
        if (color_0 == MeterColor.RED) {
            h.h.color_status = 8w2;
        } else if (color_0 == MeterColor.YELLOW) {
            h.h.color_status = 8w1;
        } else {
            h.h.color_status = 8w0;
        }
        simple_meter_0.execute_meter<MeterColor>(32w1, color_0);
        if (color_0 == MeterColor.RED) {
            h.h.color_status_2 = 8w2;
        } else if (color_0 == MeterColor.YELLOW) {
            h.h.color_status_2 = 8w1;
        } else {
            h.h.color_status_2 = 8w0;
        }
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

control update(inout headers h, inout Meta m) {
    apply {
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit<headers>(h);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
