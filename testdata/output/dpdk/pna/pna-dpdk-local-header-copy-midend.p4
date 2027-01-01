#include <core.p4>
#include <pna.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct Headers {
    H h;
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
    H local_0_h;
    @name("MainControl.tmp") H tmp;
    @hidden action pnadpdklocalheadercopy37() {
        tmp.setValid();
        tmp.a = hdr.h.a + 8w1;
        tmp.b = 8w2;
        local_0_h = tmp;
        hdr.h.a = local_0_h.b;
        hdr.h.b = local_0_h.a;
        send_to_port(32w1);
    }
    @hidden table tbl_pnadpdklocalheadercopy37 {
        actions = {
            pnadpdklocalheadercopy37();
        }
        const default_action = pnadpdklocalheadercopy37();
    }
    apply {
        tbl_pnadpdklocalheadercopy37.apply();
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    @hidden action pnadpdklocalheadercopy46() {
        pkt.emit<H>(hdr.h);
    }
    @hidden table tbl_pnadpdklocalheadercopy46 {
        actions = {
            pnadpdklocalheadercopy46();
        }
        const default_action = pnadpdklocalheadercopy46();
    }
    apply {
        tbl_pnadpdklocalheadercopy46.apply();
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
