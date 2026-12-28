#include <core.p4>
#include <ubpf_model.p4>

header h_t {
    bit<3>  a;
    bit<3>  b;
    bit<2>  a_wrapped;
    bit<12> c;
    bit<4>  c_wrapped;
}

struct Headers_t {
    h_t h;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<h_t>(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    @hidden action narrowarithmetic38() {
        headers.h.a_wrapped = 2w1;
    }
    @hidden action narrowarithmetic41() {
        headers.h.c_wrapped = 4w1;
    }
    @hidden action narrowarithmetic43() {
        headers.h.a = headers.h.a + 3w1;
        headers.h.b = headers.h.b + 3w7;
        headers.h.c = headers.h.c + 12w1;
    }
    @hidden table tbl_narrowarithmetic38 {
        actions = {
            narrowarithmetic38();
        }
        const default_action = narrowarithmetic38();
    }
    @hidden table tbl_narrowarithmetic41 {
        actions = {
            narrowarithmetic41();
        }
        const default_action = narrowarithmetic41();
    }
    @hidden table tbl_narrowarithmetic43 {
        actions = {
            narrowarithmetic43();
        }
        const default_action = narrowarithmetic43();
    }
    apply {
        if (headers.h.a + 3w1 == 3w0) {
            tbl_narrowarithmetic38.apply();
        }
        if (headers.h.c + 12w1 == 12w0) {
            tbl_narrowarithmetic41.apply();
        }
        tbl_narrowarithmetic43.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action narrowarithmetic51() {
        packet.emit<h_t>(headers.h);
    }
    @hidden table tbl_narrowarithmetic51 {
        actions = {
            narrowarithmetic51();
        }
        const default_action = narrowarithmetic51();
    }
    apply {
        tbl_narrowarithmetic51.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
