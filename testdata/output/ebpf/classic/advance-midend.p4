#include <core.p4>
#include <ebpf_model.p4>

header test_header {
    bit<8> value;
}

header next_header {
    bit<8> value;
}

struct Headers_t {
    test_header first;
    next_header next;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<test_header>(headers.first);
        p.advance(32w128);
        p.extract<next_header>(headers.next);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @hidden action advance34() {
        pass = true;
    }
    @hidden action advance36() {
        pass = false;
    }
    @hidden table tbl_advance34 {
        actions = {
            advance34();
        }
        const default_action = advance34();
    }
    @hidden table tbl_advance36 {
        actions = {
            advance36();
        }
        const default_action = advance36();
    }
    apply {
        if (headers.next.value == 8w1) {
            tbl_advance34.apply();
        } else {
            tbl_advance36.apply();
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
