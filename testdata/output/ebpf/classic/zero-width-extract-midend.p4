#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

header H {
    bit<1> flag;
    bit<0> empty;
    bit<7> value;
}

struct Headers {
    Ethernet ethernet;
    H        h;
}

parser Parse(packet_in p, out Headers h) {
    state start {
        p.extract<Ethernet>(h.ethernet);
        p.extract<H>(h.h);
        transition accept;
    }
}

control Filter(inout Headers h, out bool pass) {
    @hidden action zerowidthextract32() {
        pass = (bool)h.h.flag && h.h.value == 7w0x35;
    }
    @hidden table tbl_zerowidthextract32 {
        actions = {
            zerowidthextract32();
        }
        const default_action = zerowidthextract32();
    }
    apply {
        tbl_zerowidthextract32.apply();
    }
}

ebpfFilter<Headers>(Parse(), Filter()) main;
