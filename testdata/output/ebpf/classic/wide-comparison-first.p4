#include <core.p4>
#include <ebpf_model.p4>

header wide_t {
    bit<8>   op;
    bit<128> a;
    bit<128> b;
}

struct Headers_t {
    wide_t wide;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<wide_t>(headers.wide);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    apply {
        if (headers.wide.op == 8w0) {
            pass = headers.wide.a == headers.wide.b;
        } else if (headers.wide.op == 8w1) {
            pass = headers.wide.a != headers.wide.b;
        } else {
            pass = false;
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
