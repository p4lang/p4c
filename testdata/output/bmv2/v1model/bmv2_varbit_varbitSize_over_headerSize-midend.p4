#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<8>    a;
    varbit<8> b;
}

struct Headers {
    ethernet_t eth_hdr;
    H          h1;
    H          h2;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<ethernet_t>(h.eth_hdr);
        pkt.extract<H>(h.h1, 32w10);
        pkt.extract<H>(h.h2, 32w8);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @hidden action bmv2_varbit_varbitSize_over_headerSize47() {
        h.eth_hdr.eth_type = 16w5;
    }
    @hidden table tbl_bmv2_varbit_varbitSize_over_headerSize47 {
        actions = {
            bmv2_varbit_varbitSize_over_headerSize47();
        }
        const default_action = bmv2_varbit_varbitSize_over_headerSize47();
    }
    apply {
        if (h.h1.b == h.h2.b) {
            tbl_bmv2_varbit_varbitSize_over_headerSize47.apply();
        }
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h1);
        pkt.emit<H>(h.h2);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
