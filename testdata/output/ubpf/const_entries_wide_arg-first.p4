#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32>  a;
    bit<128> b;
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
    action set_b(bit<128> data) {
        headers.h.b = data;
    }
    table tbl {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            set_b();
            NoAction();
        }
        default_action = set_b(128w0x112233445566778899aabbccddeeff00);
        const entries = {
                        32w1 : set_b(128w0x112233445566778899aabbccddeeff00);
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
