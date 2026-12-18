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
    @name("BenchIngress.x_4") bit<8> x_7;
    @name("BenchIngress.retval_1") bit<8> retval;
    @name("BenchIngress.tmp") bit<8> tmp;
    @name("BenchIngress.tmp_0") bit<8> tmp_0;
    @name("BenchIngress.x_0") bit<8> x_8;
    @name("BenchIngress.retval_0") bit<8> retval_0;
    @name("BenchIngress.inlinedRetval") bit<8> inlinedRetval_6;
    @name("BenchIngress.x_1") bit<8> x_9;
    @name("BenchIngress.retval") bit<8> retval_1;
    @name("BenchIngress.inlinedRetval_0") bit<8> inlinedRetval_7;
    @name("BenchIngress.inlinedRetval_3") bit<8> inlinedRetval_8;
    @name("BenchIngress.x_5") bit<8> x_10;
    @name("BenchIngress.retval_2") bit<8> retval_2;
    @name("BenchIngress.tmp_1") bit<8> tmp_1;
    @name("BenchIngress.tmp_2") bit<8> tmp_2;
    @name("BenchIngress.x_2") bit<8> x_11;
    @name("BenchIngress.retval") bit<8> retval_7;
    @name("BenchIngress.inlinedRetval_1") bit<8> inlinedRetval_9;
    @name("BenchIngress.x_3") bit<8> x_12;
    @name("BenchIngress.retval_0") bit<8> retval_8;
    @name("BenchIngress.inlinedRetval_2") bit<8> inlinedRetval_10;
    @name("BenchIngress.inlinedRetval_4") bit<8> inlinedRetval_11;
    @name("BenchIngress.x_6") bit<8> x_13;
    @name("BenchIngress.retval_1") bit<8> retval_9;
    @name("BenchIngress.tmp") bit<8> tmp_7;
    @name("BenchIngress.tmp_0") bit<8> tmp_8;
    @name("BenchIngress.x_0") bit<8> x_14;
    @name("BenchIngress.retval_0") bit<8> retval_10;
    @name("BenchIngress.inlinedRetval") bit<8> inlinedRetval_12;
    @name("BenchIngress.x_1") bit<8> x_15;
    @name("BenchIngress.retval") bit<8> retval_11;
    @name("BenchIngress.inlinedRetval_0") bit<8> inlinedRetval_13;
    @name("BenchIngress.inlinedRetval_5") bit<8> inlinedRetval_14;
    apply {
        x_7 = h.h0.value;
        x_8 = x_7;
        retval_0 = x_8 + 8w253;
        inlinedRetval_6 = retval_0;
        tmp = inlinedRetval_6;
        x_9 = tmp;
        retval_1 = x_9 ^ 8w17;
        inlinedRetval_7 = retval_1;
        tmp_0 = inlinedRetval_7;
        retval = tmp_0;
        inlinedRetval_8 = retval;
        h.h0.value = inlinedRetval_8;
        x_10 = h.h0.value;
        x_11 = x_10;
        retval_7 = x_11 ^ 8w17;
        inlinedRetval_9 = retval_7;
        tmp_1 = inlinedRetval_9;
        x_12 = tmp_1;
        retval_8 = x_12 + 8w253;
        inlinedRetval_10 = retval_8;
        tmp_2 = inlinedRetval_10;
        retval_2 = tmp_2;
        inlinedRetval_11 = retval_2;
        h.h0.value = inlinedRetval_11;
        x_13 = h.h0.value;
        x_14 = x_13;
        retval_10 = x_14 + 8w253;
        inlinedRetval_12 = retval_10;
        tmp_7 = inlinedRetval_12;
        x_15 = tmp_7;
        retval_11 = x_15 ^ 8w17;
        inlinedRetval_13 = retval_11;
        tmp_8 = inlinedRetval_13;
        retval_9 = tmp_8;
        inlinedRetval_14 = retval_9;
        h.h0.value = inlinedRetval_14;
        s.egress_spec = 9w1;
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
        p.emit<headers_t>(h);
    }
}

V1Switch<headers_t, metadata_t>(BenchParser(), BenchVerify(), BenchIngress(), BenchEgress(), BenchUpdate(), BenchDeparser()) main;
