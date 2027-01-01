#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

header pair_t {
    bit<8> a;
    bit<8> b;
}

struct headers_t {
    ethernet_t eth;
    pair_t     pair;
}

struct metadata_t {
}

parser p(packet_in pkt, out headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(h.eth);
        pkt.extract<pair_t>(h.pair);
        transition accept;
    }
}

control vrfy(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control ingress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
        h.eth.setValid();
        h.eth = (ethernet_t){dst = h.eth.src,src = h.eth.dst,etherType = h.eth.etherType};
        h.pair.setValid();
        h = (headers_t){eth = h.eth,pair = (pair_t){a = h.pair.b,b = h.pair.a}};
        sm.egress_spec = 9w1;
    }
}

control egress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
    }
}

control update(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit<ethernet_t>(h.eth);
        pkt.emit<pair_t>(h.pair);
    }
}

V1Switch<headers_t, metadata_t>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
