#include <core.p4>

error {
    InvalidHeaderValue
}
#include <ebpf_model.p4>

header test_header {
    bit<8> value;
}

struct Headers_t {
    test_header first;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<test_header>(headers.first);
        verify(headers.first.value == 8w1, error.InvalidHeaderValue);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @hidden action verify35() {
        pass = true;
    }
    @hidden table tbl_verify35 {
        actions = {
            verify35();
        }
        const default_action = verify35();
    }
    apply {
        tbl_verify35.apply();
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
