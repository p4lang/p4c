#include <core.p4>
#include <ebpf_model.p4>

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

parser ParserImpl(packet_in p, out Headers_t hdr) {
    state start {
        p.extract<Wide_t>(hdr.wide);
        transition accept;
    }
}

control Filter(inout Headers_t hdr, out bool pass) {
    @name("Filter.copy") bit<128> copy_0;
    apply {
        copy_0 = hdr.wide.value;
        pass = hdr.wide.value[63:0] == hdr.wide.low64 && hdr.wide.value[31:0] == hdr.wide.low32 && (bit<8>)copy_0 == hdr.wide.low8 && hdr.wide.value[0:0] == hdr.wide.low1 && hdr.wide.value[19:0] == hdr.wide.low20;
    }
}

ebpfFilter<Headers_t>(ParserImpl(), Filter()) main;
