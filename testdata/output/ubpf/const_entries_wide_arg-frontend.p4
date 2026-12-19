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
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("pipe.set_b") action set_b(@name("data") bit<128> data_1) {
        headers.h.b = data_1;
    }
    @name("pipe.tbl") table tbl_0 {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            set_b();
            NoAction_1();
        }
        default_action = set_b(128w0x112233445566778899aabbccddeeff00);
        const entries = {
                        32w1 : set_b(128w0x112233445566778899aabbccddeeff00);
        }
    }
    apply {
        tbl_0.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit<hdr_t>(headers.h);
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
