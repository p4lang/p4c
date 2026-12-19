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
    @name("pipe.sub_b") action sub_b(@name("x") bit<32> x, @name("y") bit<32> y) {
        headers.h.b = x - y;
    }
    @name("pipe.sub_c") action sub_c(@name("x") bit<32> x_2, @name("y") bit<32> y_2) {
        headers.h.c = x_2 - y_2;
    }
    @name("pipe.tbl_const") table tbl_const_0 {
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
    @name("pipe.tbl_control") table tbl_control_0 {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            sub_c();
        }
        default_action = sub_c(y_2 = 32w2, x_2 = 32w9);
    }
    apply {
        tbl_const_0.apply();
        tbl_control_0.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action const_entries_named_args59() {
        packet.emit<hdr_t>(headers.h);
    }
    @hidden table tbl_const_entries_named_args59 {
        actions = {
            const_entries_named_args59();
        }
        const default_action = const_entries_named_args59();
    }
    apply {
        tbl_const_entries_named_args59.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
