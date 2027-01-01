#include <core.p4>
#include <pna.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct Headers {
    H g;
    H h;
    H k;
}

struct Metadata {
}

parser MainParser(packet_in pkt, out Headers hdr, inout Metadata meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control PreControl(in Headers hdr, inout Metadata meta, in pna_pre_input_metadata_t istd, inout pna_pre_output_metadata_t ostd) {
    apply {
    }
}

control MainControl(inout Headers hdr, inout Metadata meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("MainControl.l") H l_0;
    @hidden action pnadpdkissue5560l41() {
        l_0 = (H){a = hdr.h.a,b = 8w5};
    }
    @hidden action pnadpdkissue5560l36() {
        hdr.g = (H){a = hdr.h.b,b = 8w1};
        l_0 = hdr.h;
    }
    @hidden action pnadpdkissue5560l43() {
        hdr.k.setValid();
        hdr.k.a = l_0.a;
        hdr.k.b = 8w7;
        hdr.h = (H){a = hdr.h.b,b = hdr.h.a};
        send_to_port(32w0);
    }
    @hidden table tbl_pnadpdkissue5560l36 {
        actions = {
            pnadpdkissue5560l36();
        }
        const default_action = pnadpdkissue5560l36();
    }
    @hidden table tbl_pnadpdkissue5560l41 {
        actions = {
            pnadpdkissue5560l41();
        }
        const default_action = pnadpdkissue5560l41();
    }
    @hidden table tbl_pnadpdkissue5560l43 {
        actions = {
            pnadpdkissue5560l43();
        }
        const default_action = pnadpdkissue5560l43();
    }
    apply {
        tbl_pnadpdkissue5560l36.apply();
        if (hdr.h.b == 8w2) {
            tbl_pnadpdkissue5560l41.apply();
        }
        tbl_pnadpdkissue5560l43.apply();
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    @hidden action pnadpdkissue5560l55() {
        pkt.emit<H>(hdr.g);
        pkt.emit<H>(hdr.h);
        pkt.emit<H>(hdr.k);
    }
    @hidden table tbl_pnadpdkissue5560l55 {
        actions = {
            pnadpdkissue5560l55();
        }
        const default_action = pnadpdkissue5560l55();
    }
    apply {
        tbl_pnadpdkissue5560l55.apply();
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
