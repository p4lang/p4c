#include <core.p4>
#include <ebpf_model.p4>

header H {
    bit<1>  flag;
    bit<64> value;
    bit<7>  padding;
    bit<8>  trailer;
}

struct Headers {
    H h;
}

parser Parse(packet_in p, out Headers h) {
    state start {
        p.extract<H>(h.h);
        transition accept;
    }
}

control Filter(inout Headers h, out bool pass) {
    apply {
        pass = h.h.value == 64w0x8000000000000001;
    }
}

ebpfFilter<Headers>(Parse(), Filter()) main;
