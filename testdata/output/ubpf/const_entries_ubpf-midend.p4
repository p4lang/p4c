#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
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
    @name("pipe.set_b") action set_b(@name("data") bit<32> data_2) {
        headers.h.b = data_2;
    }
    @name("pipe.add") action add(@name("data") bit<32> data_3) {
        headers.h.b = headers.h.a + data_3;
    }
    @name("pipe.tbl") table tbl_0 {
        key = {
            headers.h.a: exact @name("headers.h.a");
        }
        actions = {
            set_b();
            add();
        }
        default_action = set_b(32w0xdead);
        const entries = {
                        32w0x1 : set_b(32w0x11111111);
                        32w0x2 : add(32w5);
        }
    }
    apply {
        tbl_0.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action const_entries_ubpf52() {
        packet.emit<hdr_t>(headers.h);
    }
    @hidden table tbl_const_entries_ubpf52 {
        actions = {
            const_entries_ubpf52();
        }
        const default_action = const_entries_ubpf52();
    }
    apply {
        tbl_const_entries_ubpf52.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
