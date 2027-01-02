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
        p.extract<word_t>(h.selector);
        transition select(h.selector.value) {
            8w0: left;
            default: right;
        }
    }
    state left {
        p.extract<word_t>(h.first);
        transition left_tail;
    }
    state left_tail {
        p.extract<word_t>(h.second);
        transition keep;
    }
    state right {
        p.extract<word_t>(h.second);
        transition right_tail;
    }
    state right_tail {
        p.extract<word_t>(h.first);
        transition join;
    }
    @name("keep") state keep {
        transition join;
    }
    @name("join") state join {
        p.extract<word_t>(h.last);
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
