#include <core.p4>
#include <pna.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct Headers {
    H h;
    H g;
}

struct Metadata {
}

parser MainParser(packet_in pkt, out Headers hdr, inout Metadata meta, in pna_main_parser_input_metadata_t istd) {
    @name("MainParser.p") H[2] p_0;
    state start {
        p_0[0].setInvalid();
        p_0[1].setInvalid();
        pkt.extract<H>(p_0.next);
        pkt.extract<H>(p_0.next);
        hdr.h = p_0[0];
        hdr.g = p_0[1];
        transition accept;
    }
}

control PreControl(in Headers hdr, inout Metadata meta, in pna_pre_input_metadata_t istd, inout pna_pre_output_metadata_t ostd) {
    apply {
    }
}

control MainControl(inout Headers hdr, inout Metadata meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("MainControl.s") H[2] s_0;
    @hidden action pnadpdklocalheaderstack39() {
        s_0[0].setInvalid();
        s_0[1].setInvalid();
        s_0[0] = hdr.h;
        s_0[1] = hdr.g;
        s_0[0].a = s_0[0].a + 8w1;
        hdr.g = s_0[0];
        hdr.h = s_0[1];
        send_to_port(32w1);
    }
    @hidden table tbl_pnadpdklocalheaderstack39 {
        actions = {
            pnadpdklocalheaderstack39();
        }
        const default_action = pnadpdklocalheaderstack39();
    }
    apply {
        tbl_pnadpdklocalheaderstack39.apply();
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    @hidden action pnadpdklocalheaderstack50() {
        pkt.emit<H>(hdr.h);
        pkt.emit<H>(hdr.g);
    }
    @hidden table tbl_pnadpdklocalheaderstack50 {
        actions = {
            pnadpdklocalheaderstack50();
        }
        const default_action = pnadpdklocalheaderstack50();
    }
    apply {
        tbl_pnadpdklocalheaderstack50.apply();
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
