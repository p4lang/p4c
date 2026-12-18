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
        p.extract<word_t>(h.second);
        transition keep;
    }
    state right {
        p.extract<word_t>(h.second);
        p.extract<word_t>(h.first);
        transition join;
    }
    @name("BenchParser.keep") state keep {
        transition join;
    }
    @name("BenchParser.join") state join {
        p.extract<word_t>(h.last);
        transition accept;
    }
}

control BenchVerify(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control BenchIngress(inout headers_t h, inout metadata_t m, inout standard_metadata_t s) {
    @hidden action parserchaincollapse66() {
        s.egress_spec = 9w1;
    }
    @hidden table tbl_parserchaincollapse66 {
        actions = {
            parserchaincollapse66();
        }
        const default_action = parserchaincollapse66();
    }
    apply {
        tbl_parserchaincollapse66.apply();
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
        p.emit<word_t>(h.selector);
        p.emit<word_t>(h.first);
        p.emit<word_t>(h.second);
        p.emit<word_t>(h.last);
    }
}

V1Switch<headers_t, metadata_t>(BenchParser(), BenchVerify(), BenchIngress(), BenchEgress(), BenchUpdate(), BenchDeparser()) main;
