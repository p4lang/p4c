#include <core.p4>
#include <ubpf_model.p4>

header Wide_t {
    bit<128> value;
    bit<64>  low64;
    bit<32>  low32;
    bit<8>   low8;
    bit<3>   pad;
    bit<1>   low1;
    bit<20>  low20;
}

struct Headers_t {
    Wide_t wide;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t hdr, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<Wide_t>(hdr.wide);
        transition accept;
    }
}

control pipe(inout Headers_t hdr, inout metadata meta, inout standard_metadata std_meta) {
    @name("pipe.copy") bit<128> copy_0;
    @name("pipe.match") bool match_0;
    apply {
        copy_0 = hdr.wide.value;
        match_0 = hdr.wide.value[63:0] == hdr.wide.low64 && hdr.wide.value[31:0] == hdr.wide.low32 && (bit<8>)copy_0 == hdr.wide.low8 && hdr.wide.value[0:0] == hdr.wide.low1 && hdr.wide.value[19:0] == hdr.wide.low20;
        if (match_0) {
            ;
        } else {
            mark_to_drop();
        }
    }
}

control dprs(packet_out packet, in Headers_t hdr) {
    apply {
        packet.emit<Wide_t>(hdr.wide);
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
