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
    bit<32> idx;
}

struct headers {
    ethernet_t eth_hdr;
    H          h;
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
    @name("ingress.color") bit<2> color_0;
    @name("ingress.simple_meter") meter(32w1024, MeterType.bytes) simple_meter_0;
    @hidden action bmv2_meter_1l51() {
        h.h.color_status = 8w2;
    }
    @hidden action bmv2_meter_1l53() {
        h.h.color_status = 8w1;
    }
    @hidden action bmv2_meter_1l55() {
        h.h.color_status = 8w0;
    }
    @hidden action bmv2_meter_1l49() {
        simple_meter_0.execute_meter<bit<2>>(h.h.idx, color_0);
    }
    @hidden table tbl_bmv2_meter_1l49 {
        actions = {
            bmv2_meter_1l49();
        }
        const default_action = bmv2_meter_1l49();
    }
    @hidden table tbl_bmv2_meter_1l51 {
        actions = {
            bmv2_meter_1l51();
        }
        const default_action = bmv2_meter_1l51();
    }
    @hidden table tbl_bmv2_meter_1l53 {
        actions = {
            bmv2_meter_1l53();
        }
        const default_action = bmv2_meter_1l53();
    }
    @hidden table tbl_bmv2_meter_1l55 {
        actions = {
            bmv2_meter_1l55();
        }
        const default_action = bmv2_meter_1l55();
    }
    apply {
        tbl_bmv2_meter_1l49.apply();
        if (color_0 == 2w2) {
            tbl_bmv2_meter_1l51.apply();
        } else if (color_0 == 2w1) {
            tbl_bmv2_meter_1l53.apply();
        } else {
            tbl_bmv2_meter_1l55.apply();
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
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
