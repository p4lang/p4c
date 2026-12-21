// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header word_t {
    bit<8> value;
}

struct headers_t {
    word_t selector;
    word_t first;
    word_t second;
    word_t last;
}

struct metadata_t {
    bit<8> x;
}

parser BenchParser(packet_in p, out headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    state start {
        p.extract(h.selector);
        transition select(h.selector.value) {
            0: left;
            default: right;
        }
    }
    state left {
        p.extract(h.first);
        transition left_tail;
    }
    state left_tail {
        p.extract(h.second);
        transition keep;
    }
    state right {
        p.extract(h.second);
        transition right_tail;
    }
    state right_tail {
        p.extract(h.first);
        transition join;
    }
    @name("keep") state keep {
        transition join;
    }
    @name("join") state join {
        p.extract(h.last);
        transition tail;
    }
    state tail {
        transition accept;
    }
}

control BenchVerify(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control BenchIngress(inout headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    apply {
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
