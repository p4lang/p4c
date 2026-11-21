#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
    bit<8>  index;
}

header H {
    bit<32> a;
}

struct headers {
    ethernet_t eth_hdr;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        hdr.eth_hdr.index = 8w12;
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_slices42() {
        h.eth_hdr.index = 8w0;
    }
    @hidden action bmv2_slices40() {
        h.eth_hdr.index[1:0] = 2w3;
    }
    @hidden table tbl_bmv2_slices40 {
        actions = {
            bmv2_slices40();
        }
        const default_action = bmv2_slices40();
    }
    @hidden table tbl_bmv2_slices42 {
        actions = {
            bmv2_slices42();
        }
        const default_action = bmv2_slices42();
    }
    apply {
        tbl_bmv2_slices40.apply();
        if (h.eth_hdr.index == 8w15) {
            tbl_bmv2_slices42.apply();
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
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
