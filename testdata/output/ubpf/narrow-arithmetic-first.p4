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
    apply {
        if (headers.h.a + 3w1 == 3w0) {
            headers.h.a_wrapped = 2w1;
        }
        if (headers.h.c + 12w1 == 12w0) {
            headers.h.c_wrapped = 4w1;
        }
        headers.h.a = headers.h.a + 3w1;
        headers.h.b = headers.h.b + 3w7;
        headers.h.c = headers.h.c + 12w1;
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit<h_t>(headers.h);
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
