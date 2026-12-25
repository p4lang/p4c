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
    ethernet_t tmp;
    pair_t tmp_0_pair;
    @hidden action headerinitializeralias42() {
        h.eth.setValid();
        tmp.setValid();
        tmp.dst = h.eth.src;
        tmp.src = h.eth.dst;
        tmp.etherType = h.eth.etherType;
        h.eth = tmp;
        h.pair.setValid();
        tmp_0_pair.setValid();
        tmp_0_pair.a = h.pair.b;
        tmp_0_pair.b = h.pair.a;
        h.eth = tmp;
        h.pair = tmp_0_pair;
        sm.egress_spec = 9w1;
    }
    @hidden table tbl_headerinitializeralias42 {
        actions = {
            headerinitializeralias42();
        }
        const default_action = headerinitializeralias42();
    }
    apply {
        tbl_headerinitializeralias42.apply();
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
