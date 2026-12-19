#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
    bit<32> b;
    bit<32> c;
}

struct Headers_t {
    hdr_t h;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<hdr_t>(headers.h);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    action sub_b(bit<32> x, bit<32> y) {
        headers.h.b = x - y;
    }
    action sub_c(bit<32> x, bit<32> y) {
        headers.h.c = x - y;
    }
    table tbl_const {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            sub_b();
        }
        default_action = sub_b(y = 32w2, x = 32w3);
        const entries = {
                        32w0x1 : sub_b(y = 32w1, x = 32w8);
        }
    }
    table tbl_control {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            sub_c();
        }
        default_action = sub_c(y = 32w2, x = 32w9);
    }
    apply {
        tbl_const.apply();
        tbl_control.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit<hdr_t>(headers.h);
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
