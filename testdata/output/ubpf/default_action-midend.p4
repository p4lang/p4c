#include <core.p4>
#include <ubpf_model.p4>

header hdr_t {
    bit<32> a;
    bit<32> b;
}

header narrow_t {
    bit<3>  a;
    bit<3>  b;
    bit<2>  a_wrapped;
    bit<12> c;
    bit<4>  c_wrapped;
    int<24> d;
    int<24> e;
    bit<8>  b_copy;
    bit<8>  negative;
    bit<8>  all_ones;
    int<48> difference;
    int<48> half;
    bit<8>  top;
    bit<8>  bit1;
}

struct Headers_t {
    hdr_t    h;
    narrow_t narrow;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<hdr_t>(headers.h);
        transition select(headers.h.a) {
            32w1: parse_narrow;
            default: accept;
        }
    }
    state parse_narrow {
        p.extract<narrow_t>(headers.narrow);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    @name("pipe.add") action add(@name("data") bit<32> data_1) {
        headers.h.b = headers.h.a + data_1;
    }
    @name("pipe.tbl_a") table tbl_a_0 {
        actions = {
            add();
        }
        default_action = add(32w10);
    }
    @hidden action default_action66() {
        headers.narrow.a_wrapped = 2w1;
    }
    @hidden action default_action69() {
        headers.narrow.c_wrapped = 4w1;
    }
    @hidden action default_action72() {
        headers.narrow.negative = 8w1;
    }
    @hidden action default_action75() {
        headers.narrow.all_ones = 8w1;
    }
    @hidden action default_action81() {
        headers.narrow.bit1 = 8w1;
    }
    @hidden action default_action77() {
        headers.narrow.difference = (int<48>)(headers.narrow.d - headers.narrow.e);
        headers.narrow.half = (int<48>)((int<32>)(headers.narrow.d - headers.narrow.e) >> 1);
        headers.narrow.top = (bit<8>)((int<48>)(headers.narrow.d - headers.narrow.e))[47:44];
    }
    @hidden action default_action83() {
        headers.narrow.a = headers.narrow.a + 3w1;
        headers.narrow.b = headers.narrow.b + 3w7;
        headers.narrow.b_copy = (bit<8>)headers.narrow.b;
        headers.narrow.c = headers.narrow.c + 12w1;
    }
    @hidden table tbl_default_action66 {
        actions = {
            default_action66();
        }
        const default_action = default_action66();
    }
    @hidden table tbl_default_action69 {
        actions = {
            default_action69();
        }
        const default_action = default_action69();
    }
    @hidden table tbl_default_action72 {
        actions = {
            default_action72();
        }
        const default_action = default_action72();
    }
    @hidden table tbl_default_action75 {
        actions = {
            default_action75();
        }
        const default_action = default_action75();
    }
    @hidden table tbl_default_action77 {
        actions = {
            default_action77();
        }
        const default_action = default_action77();
    }
    @hidden table tbl_default_action81 {
        actions = {
            default_action81();
        }
        const default_action = default_action81();
    }
    @hidden table tbl_default_action83 {
        actions = {
            default_action83();
        }
        const default_action = default_action83();
    }
    apply {
        tbl_a_0.apply();
        if (headers.narrow.isValid()) {
            if (headers.narrow.a + 3w1 == 3w0) {
                tbl_default_action66.apply();
            }
            if (headers.narrow.c + 12w1 == 12w0) {
                tbl_default_action69.apply();
            }
            if (headers.narrow.d - headers.narrow.e == -24s1) {
                tbl_default_action72.apply();
            }
            if ((bit<24>)(headers.narrow.d - headers.narrow.e) == 24w0xffffff) {
                tbl_default_action75.apply();
            }
            tbl_default_action77.apply();
            if ((bool)headers.narrow.b[1:1]) {
                tbl_default_action81.apply();
            }
            tbl_default_action83.apply();
        }
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action default_action93() {
        packet.emit<hdr_t>(headers.h);
        packet.emit<narrow_t>(headers.narrow);
    }
    @hidden table tbl_default_action93 {
        actions = {
            default_action93();
        }
        const default_action = default_action93();
    }
    apply {
        tbl_default_action93.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
