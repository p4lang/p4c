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
    @name("MainControl.s") H[1] s_0;
    @name("MainControl.l") H l_0;
    @name("MainControl.u") H[1] u_0;
    @name("MainControl.t") H[1] t_0;
    apply {
        s_0 = (H[1]){(H){a = hdr.h.b,b = 8w1}};
        hdr.g = s_0[0];
        l_0 = hdr.h;
        u_0 = (H[1]){(H){a = hdr.h.a,b = 8w5}};
        if (hdr.h.b == 8w2) {
            l_0 = u_0[0];
        }
        hdr.k.setValid();
        hdr.k.a = l_0.a;
        hdr.k.b = 8w7;
        t_0 = (H[1]){(H){a = hdr.h.b,b = hdr.h.a}};
        hdr.h = t_0[0];
        send_to_port((PortId_t)32w0);
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit<Headers>(hdr);
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
