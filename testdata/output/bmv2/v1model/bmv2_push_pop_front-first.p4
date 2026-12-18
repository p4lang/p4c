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
        transition parse_hdrs;
    }
    state parse_hdrs {
        pkt.extract<ethernet_t>(hdr.eth_hdr[1]);
        pkt.extract<ethernet_t>(hdr.eth_hdr[2]);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<32> a = 32w0;
    bit<32> b = 32w0;
    bit<32> c = 32w0;
    apply {
        if (h.eth_hdr[0].isValid()) {
            a = 32w1;
            h.eth_hdr[1].index = 32w0;
            h.eth_hdr[2].index = 32w0;
        } else {
            a = 32w2;
            h.eth_hdr[1].index = 32w1;
            h.eth_hdr[2].index = 32w2;
        }
        h.eth_hdr.push_front(1);
        if (h.eth_hdr[0].isValid() && !h.eth_hdr[1].isValid() && !h.eth_hdr[2].isValid() && h.eth_hdr[0].index == 32w2) {
            b = 32w1;
        } else {
            b = 32w2;
        }
        h.eth_hdr.pop_front(2);
        if (!h.eth_hdr[0].isValid() && !h.eth_hdr[1].isValid() && h.eth_hdr[2].isValid() && h.eth_hdr[2].index == 32w2) {
            c = 32w1;
        } else {
            c = 32w2;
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
        pkt.emit<ethernet_t>(h.eth_hdr[0]);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
