#include <core.p4>
#include <ubpf_model.p4>

header unaligned_t {
    bit<1>  a;
    bit<9>  b;
    bit<4>  c;
    bit<3>  d;
    bit<12> e;
    bit<8>  f;
    bit<6>  g;
    bit<12> h;
    bit<10> i;
    bit<7>  j;
    bit<3>  k;
    bit<33> l;
    bit<20> m;
    bit<3>  n;
    bit<72> o;
    bit<5>  q;
}

struct Headers_t {
    unaligned_t unaligned;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<unaligned_t>(headers.unaligned);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    apply {
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action deparserunalignedfields53() {
        packet.emit<unaligned_t>(headers.unaligned);
    }
    @hidden table tbl_deparserunalignedfields53 {
        actions = {
            deparserunalignedfields53();
        }
        const default_action = deparserunalignedfields53();
    }
    apply {
        tbl_deparserunalignedfields53.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
