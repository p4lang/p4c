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
    @hidden action bmv2_meter_2l52() {
        h.h.color_status = 8w2;
    }
    @hidden action bmv2_meter_2l54() {
        h.h.color_status = 8w1;
    }
    @hidden action bmv2_meter_2l56() {
        h.h.color_status = 8w0;
    }
    @hidden action bmv2_meter_2l50() {
        simple_meter_0.execute_meter<bit<2>>(32w0, color_0);
    }
    @hidden action bmv2_meter_2l60() {
        h.h.color_status_2 = 8w2;
    }
    @hidden action bmv2_meter_2l62() {
        h.h.color_status_2 = 8w1;
    }
    @hidden action bmv2_meter_2l64() {
        h.h.color_status_2 = 8w0;
    }
    @hidden action bmv2_meter_2l58() {
        simple_meter_0.execute_meter<bit<2>>(32w1, color_0);
    }
    @hidden table tbl_bmv2_meter_2l50 {
        actions = {
            bmv2_meter_2l50();
        }
        const default_action = bmv2_meter_2l50();
    }
    @hidden table tbl_bmv2_meter_2l52 {
        actions = {
            bmv2_meter_2l52();
        }
        const default_action = bmv2_meter_2l52();
    }
    @hidden table tbl_bmv2_meter_2l54 {
        actions = {
            bmv2_meter_2l54();
        }
        const default_action = bmv2_meter_2l54();
    }
    @hidden table tbl_bmv2_meter_2l56 {
        actions = {
            bmv2_meter_2l56();
        }
        const default_action = bmv2_meter_2l56();
    }
    @hidden table tbl_bmv2_meter_2l58 {
        actions = {
            bmv2_meter_2l58();
        }
        const default_action = bmv2_meter_2l58();
    }
    @hidden table tbl_bmv2_meter_2l60 {
        actions = {
            bmv2_meter_2l60();
        }
        const default_action = bmv2_meter_2l60();
    }
    @hidden table tbl_bmv2_meter_2l62 {
        actions = {
            bmv2_meter_2l62();
        }
        const default_action = bmv2_meter_2l62();
    }
    @hidden table tbl_bmv2_meter_2l64 {
        actions = {
            bmv2_meter_2l64();
        }
        const default_action = bmv2_meter_2l64();
    }
    apply {
        tbl_bmv2_meter_2l50.apply();
        if (color_0 == 2w2) {
            tbl_bmv2_meter_2l52.apply();
        } else if (color_0 == 2w1) {
            tbl_bmv2_meter_2l54.apply();
        } else {
            tbl_bmv2_meter_2l56.apply();
        }
        tbl_bmv2_meter_2l58.apply();
        if (color_0 == 2w2) {
            tbl_bmv2_meter_2l60.apply();
        } else if (color_0 == 2w1) {
            tbl_bmv2_meter_2l62.apply();
        } else {
            tbl_bmv2_meter_2l64.apply();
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
