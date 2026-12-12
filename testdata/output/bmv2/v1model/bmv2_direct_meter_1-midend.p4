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
    @name("ingress.table_attached_meter") direct_meter<bit<2>>(MeterType.bytes) table_attached_meter_0;
    @name("ingress.meter_assign") action meter_assign() {
        table_attached_meter_0.read(color_0);
    }
    @name("ingress.meter_table") table meter_table_0 {
        actions = {
            meter_assign();
        }
        key = {
            h.eth_hdr.dst_addr: ternary @name("h.eth_hdr.dst_addr");
        }
        size = 16384;
        default_action = meter_assign();
        meters = table_attached_meter_0;
    }
    @hidden action bmv2_direct_meter_1l67() {
        h.h.color_status = 8w2;
    }
    @hidden action bmv2_direct_meter_1l69() {
        h.h.color_status = 8w1;
    }
    @hidden action bmv2_direct_meter_1l71() {
        h.h.color_status = 8w0;
    }
    @hidden table tbl_bmv2_direct_meter_1l67 {
        actions = {
            bmv2_direct_meter_1l67();
        }
        const default_action = bmv2_direct_meter_1l67();
    }
    @hidden table tbl_bmv2_direct_meter_1l69 {
        actions = {
            bmv2_direct_meter_1l69();
        }
        const default_action = bmv2_direct_meter_1l69();
    }
    @hidden table tbl_bmv2_direct_meter_1l71 {
        actions = {
            bmv2_direct_meter_1l71();
        }
        const default_action = bmv2_direct_meter_1l71();
    }
    apply {
        meter_table_0.apply();
        if (color_0 == 2w2) {
            tbl_bmv2_direct_meter_1l67.apply();
        } else if (color_0 == 2w1) {
            tbl_bmv2_direct_meter_1l69.apply();
        } else {
            tbl_bmv2_direct_meter_1l71.apply();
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
