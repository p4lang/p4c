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
    @hidden action widecomparison30() {
        pass = headers.wide.a == headers.wide.b;
    }
    @hidden action widecomparison32() {
        pass = headers.wide.a != headers.wide.b;
    }
    @hidden action widecomparison34() {
        pass = false;
    }
    @hidden table tbl_widecomparison30 {
        actions = {
            widecomparison30();
        }
        const default_action = widecomparison30();
    }
    @hidden table tbl_widecomparison32 {
        actions = {
            widecomparison32();
        }
        const default_action = widecomparison32();
    }
    @hidden table tbl_widecomparison34 {
        actions = {
            widecomparison34();
        }
        const default_action = widecomparison34();
    }
    apply {
        if (headers.wide.op == 8w0) {
            tbl_widecomparison30.apply();
        } else if (headers.wide.op == 8w1) {
            tbl_widecomparison32.apply();
        } else {
            tbl_widecomparison34.apply();
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
