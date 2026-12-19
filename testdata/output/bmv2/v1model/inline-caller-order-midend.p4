#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header word_t {
    bit<8> value;
}

struct headers_t {
    word_t h0;
}

struct metadata_t {
    bit<8> x;
}

parser BenchParser(packet_in p, out headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    state start {
        p.extract<word_t>(h.h0);
        transition accept;
    }
}

control BenchVerify(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control BenchIngress(inout headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    @hidden action inlinecallerorder41() {
        h.h0.value = h.h0.value + 8w253 ^ 8w17;
        h.h0.value = (h.h0.value ^ 8w17) + 8w253;
        h.h0.value = h.h0.value + 8w253 ^ 8w17;
        s.egress_spec = 9w1;
    }
    @hidden table tbl_inlinecallerorder41 {
        actions = {
            inlinecallerorder41();
        }
        const default_action = inlinecallerorder41();
    }
    apply {
        tbl_inlinecallerorder41.apply();
    }
}

control BenchEgress(inout headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    apply {
    }
}

control BenchUpdate(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control BenchDeparser(packet_out p, in headers_t h) {
    apply {
        p.emit<word_t>(h.h0);
    }
}

V1Switch<headers_t, metadata_t>(BenchParser(), BenchVerify(), BenchIngress(), BenchEgress(), BenchUpdate(), BenchDeparser()) main;
