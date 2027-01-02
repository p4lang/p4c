#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header widths_t {
    bit<8>  w8;
    bit<16> w16;
    bit<17> w17;
    bit<24> w24;
    bit<25> w25;
    bit<32> w32;
    bit<33> w33;
    bit<56> w56;
    bit<57> w57;
    bit<64> w64;
    bit<72> w72;
    int<8>  s8;
    int<16> s16;
    int<24> s24;
    int<32> s32;
    int<57> s57;
    bit<4>  pad;
    bit<7>  pad2;
}

struct headers_t {
    ethernet_t ethernet;
    widths_t   widths;
}

struct metadata_t {
    bit<8> unused;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        pkt.extract<widths_t>(hdr.widths);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenscalarwidths45() {
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenscalarwidths45 {
        actions = {
            tccodegenscalarwidths45();
        }
        const default_action = tccodegenscalarwidths45();
    }
    apply {
        tbl_tccodegenscalarwidths45.apply();
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenscalarwidths50() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<widths_t>(hdr.widths);
    }
    @hidden table tbl_tccodegenscalarwidths50 {
        actions = {
            tccodegenscalarwidths50();
        }
        const default_action = tccodegenscalarwidths50();
    }
    apply {
        tbl_tccodegenscalarwidths50.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
