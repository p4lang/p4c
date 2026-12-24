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
    @name("pipe.tmp") bit<16> tmp;
    @name("pipe.tmp_0") bit<16> tmp_0;
    @name("pipe.sub") action sub(@name("x") bit<32> x, @name("y") bit<32> y) {
        headers.h.a = x - y;
    }
    @name("pipe.tbl") table tbl_0 {
        actions = {
            sub();
        }
        default_action = sub(y = 32w1, x = 32w8);
    }
    @hidden action issue6196l43() {
        tmp = csum_replace2(new = 16w2, old = 16w1, csum = 16w0x1234);
        headers.h.b = (bit<32>)tmp;
        tmp_0 = csum_replace2(16w0x1234, 16w1, 16w2);
        headers.h.c = (bit<32>)tmp_0;
    }
    @hidden table tbl_issue6196l43 {
        actions = {
            issue6196l43();
        }
        const default_action = issue6196l43();
    }
    apply {
        tbl_0.apply();
        tbl_issue6196l43.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action issue6196l49() {
        packet.emit<hdr_t>(headers.h);
    }
    @hidden table tbl_issue6196l49 {
        actions = {
            issue6196l49();
        }
        const default_action = issue6196l49();
    }
    apply {
        tbl_issue6196l49.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
