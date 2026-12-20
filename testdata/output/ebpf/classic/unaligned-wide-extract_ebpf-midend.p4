#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

header H {
    bit<1>  flag;
    bit<64> value;
    bit<7>  padding;
    bit<8>  trailer;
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
    @hidden action unalignedwideextract_ebpf33() {
        pass = h.h.value == 64w0x8000000000000001;
    }
    @hidden table tbl_unalignedwideextract_ebpf33 {
        actions = {
            unalignedwideextract_ebpf33();
        }
        const default_action = unalignedwideextract_ebpf33();
    }
    apply {
        tbl_unalignedwideextract_ebpf33.apply();
    }
}

ebpfFilter<Headers>(Parse(), Filter()) main;
