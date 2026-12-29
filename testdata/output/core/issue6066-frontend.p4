#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

struct headers_t {
}

struct metadata_t {
}

parser MyParser(packet_in pkt, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    state start {
        transition accept;
    }
}

control MyVerify(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control MyIngress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    @name("MyIngress.tmp") bit<9> tmp;
    @name("MyIngress.x_0") bit<9> x;
    @name("MyIngress.retval_0") bit<9> retval;
    @name("MyIngress.inlinedRetval") bit<9> inlinedRetval_1;
    @name("MyIngress.x_1") bit<9> x_2;
    @name("MyIngress.retval") bit<9> retval_0;
    @name("MyIngress.inlinedRetval_0") bit<9> inlinedRetval_2;
    apply {
        x = 9w1;
        retval = x;
        inlinedRetval_1 = retval;
        tmp = inlinedRetval_1;
        x_2 = tmp;
        retval_0 = x_2;
        inlinedRetval_2 = retval_0;
        sm.egress_spec = inlinedRetval_2;
    }
}

control MyEgress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    apply {
    }
}

control MyCompute(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control MyDeparser(packet_out pkt, in headers_t hdr) {
    apply {
    }
}

V1Switch<headers_t, metadata_t>(MyParser(), MyVerify(), MyIngress(), MyEgress(), MyCompute(), MyDeparser()) main;
