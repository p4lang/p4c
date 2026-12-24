#include <core.p4>
#include <ebpf_model.p4>

struct Headers_t {
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @hidden action bool22() {
        pass = true;
    }
    @hidden table tbl_bool22 {
        actions = {
            bool22();
        }
        const default_action = bool22();
    }
    apply {
        tbl_bool22.apply();
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
