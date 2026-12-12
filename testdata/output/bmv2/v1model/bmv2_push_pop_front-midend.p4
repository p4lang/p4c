#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
    bit<32> index;
}

struct headers {
    ethernet_t[3] eth_hdr;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr[1]);
        pkt.extract<ethernet_t>(hdr.eth_hdr[2]);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_push_pop_front41() {
        h.eth_hdr[1].index = 32w0;
        h.eth_hdr[2].index = 32w0;
    }
    @hidden action bmv2_push_pop_front45() {
        h.eth_hdr[1].index = 32w1;
        h.eth_hdr[2].index = 32w2;
    }
    @hidden action bmv2_push_pop_front48() {
        h.eth_hdr.push_front(1);
        h.eth_hdr.pop_front(2);
    }
    @hidden table tbl_bmv2_push_pop_front41 {
        actions = {
            bmv2_push_pop_front41();
        }
        const default_action = bmv2_push_pop_front41();
    }
    @hidden table tbl_bmv2_push_pop_front45 {
        actions = {
            bmv2_push_pop_front45();
        }
        const default_action = bmv2_push_pop_front45();
    }
    @hidden table tbl_bmv2_push_pop_front48 {
        actions = {
            bmv2_push_pop_front48();
        }
        const default_action = bmv2_push_pop_front48();
    }
    apply {
        if (h.eth_hdr[0].isValid()) {
            tbl_bmv2_push_pop_front41.apply();
        } else {
            tbl_bmv2_push_pop_front45.apply();
        }
        tbl_bmv2_push_pop_front48.apply();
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
        pkt.emit<ethernet_t>(h.eth_hdr[0]);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
