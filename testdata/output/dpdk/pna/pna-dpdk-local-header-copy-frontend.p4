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
    @name("MainControl.local") Headers local_0;
    @name("MainControl.tmp") H tmp;
    @name("MainControl.tmp_0") bit<8> tmp_0;
    @name("MainControl.tmp_1") bit<8> tmp_1;
    @name("MainControl.tmp_2") bit<8> tmp_2;
    @name("MainControl.x_0") bit<8> x;
    @name("MainControl.retval") bit<8> retval;
    @name("MainControl.inlinedRetval") bit<8> inlinedRetval_0;
    apply {
        x = hdr.h.a;
        retval = x + 8w1;
        inlinedRetval_0 = retval;
        tmp_1 = inlinedRetval_0;
        tmp_0 = tmp_1;
        tmp_2 = 8w2;
        tmp.setValid();
        tmp = (H){a = tmp_0,b = tmp_2};
        local_0 = (Headers){h = tmp};
        hdr.h.a = local_0.h.b;
        hdr.h.b = local_0.h.a;
        send_to_port((PortId_t)32w1);
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit<Headers>(hdr);
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
