#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header opt_t {
    bit<8> opt;
}

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<8> a;
    bit<8> a1;
    bit<8> b;
}

struct Headers {
    opt_t      opt;
    ethernet_t u_e;
    H          u_h;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<opt_t>(h.opt);
        transition select(h.opt.opt) {
            8w0x0: parse_e;
            8w0x1: parse_h;
            default: accept;
        }
    }
    state parse_e {
        pkt.extract<ethernet_t>(h.u_e);
        h.u_h.setInvalid();
        transition accept;
    }
    state parse_h {
        pkt.extract<H>(h.u_h);
        h.u_e.setInvalid();
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @hidden action bmv2_invalid_hu_1l62() {
        h.u_e.setInvalid();
    }
    @hidden table tbl_bmv2_invalid_hu_1l62 {
        actions = {
            bmv2_invalid_hu_1l62();
        }
        const default_action = bmv2_invalid_hu_1l62();
    }
    apply {
        tbl_bmv2_invalid_hu_1l62.apply();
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
        pkt.emit<opt_t>(h.opt);
        pkt.emit<ethernet_t>(h.u_e);
        pkt.emit<H>(h.u_h);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
