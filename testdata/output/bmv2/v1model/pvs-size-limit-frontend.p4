#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header data_t {
    bit<32> value;
    bit<8>  matched;
}

struct headers_t {
    data_t data;
}

struct metadata_t {
}

parser p(packet_in pkt, out headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    @name("p.pvs") value_set<bit<32>>(4) pvs_0;
    state start {
        pkt.extract<data_t>(h.data);
        transition select(h.data.value) {
            pvs_0: in_set;
            default: accept;
        }
    }
    state in_set {
        h.data.matched = 8w1;
        transition accept;
    }
}

control vrfy(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control ingress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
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
        pkt.emit<data_t>(h.data);
    }
}

V1Switch<headers_t, metadata_t>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
