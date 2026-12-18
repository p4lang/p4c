// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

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
        p.extract(h.h0);
        transition accept;
    }
}

bit<8> leaf(in bit<8> x) {
    return x ^ 8w17;
}
bit<8> other(in bit<8> x) {
    return x - 8w3;
}
bit<8> first(in bit<8> x) {
    return leaf(other(x));
}
bit<8> second(in bit<8> x) {
    return other(leaf(x));
}
control Leaf(inout bit<8> x) {
    apply {
        x = first(x);
    }
}

control Other(inout bit<8> x) {
    apply {
        x = second(x);
    }
}

control Wrapper(inout bit<8> x) {
    Leaf() leaf_inst;
    Other() other_inst;
    apply {
        leaf_inst.apply(x);
        other_inst.apply(x);
    }
}

control BenchVerify(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control BenchIngress(inout headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    Wrapper() wrap;
    Leaf() leaf_inst;
    apply {
        wrap.apply(h.h0.value);
        leaf_inst.apply(h.h0.value);
        s.egress_spec = 1;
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
        p.emit(h);
    }
}

V1Switch(BenchParser(), BenchVerify(), BenchIngress(), BenchEgress(), BenchUpdate(), BenchDeparser()) main;
