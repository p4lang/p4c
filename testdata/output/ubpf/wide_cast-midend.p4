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
    @hidden action wide_cast45() {
        mark_to_drop();
    }
    @hidden table tbl_wide_cast45 {
        actions = {
            wide_cast45();
        }
        const default_action = wide_cast45();
    }
    apply {
        if (hdr.wide.value[63:0] == hdr.wide.low64 && hdr.wide.value[31:0] == hdr.wide.low32 && (bit<8>)hdr.wide.value == hdr.wide.low8 && hdr.wide.value[0:0] == hdr.wide.low1 && hdr.wide.value[19:0] == hdr.wide.low20) {
            ;
        } else {
            tbl_wide_cast45.apply();
        }
    }
}

control dprs(packet_out packet, in Headers_t hdr) {
    @hidden action wide_cast52() {
        packet.emit<Wide_t>(hdr.wide);
    }
    @hidden table tbl_wide_cast52 {
        actions = {
            wide_cast52();
        }
        const default_action = wide_cast52();
    }
    apply {
        tbl_wide_cast52.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
