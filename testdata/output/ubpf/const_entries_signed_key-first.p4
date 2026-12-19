#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    int<8>  a;
    bit<32> b;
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
    action set_b(bit<32> data) {
        headers.h.b = data;
    }
    table tbl {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            set_b();
        }
        default_action = set_b(32w0xdead);
        const entries = {
                        -8s1 : set_b(32w0x11111111);
        }
    }
    apply {
        tbl.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit<hdr_t>(headers.h);
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
