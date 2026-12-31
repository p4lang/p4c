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
    apply {
        H[1] s = (H[1]){(H){a = hdr.h.b,b = 8w1}};
        hdr.g = s[0];
        H l = hdr.h;
        H[1] u = (H[1]){(H){a = hdr.h.a,b = 8w5}};
        if (hdr.h.b == 8w2) {
            l = u[0];
        }
        hdr.k.setValid();
        hdr.k.a = l.a;
        hdr.k.b = 8w7;
        H[1] t = (H[1]){(H){a = hdr.h.b,b = hdr.h.a}};
        hdr.h = t[0];
        send_to_port((PortId_t)32w0);
    }
}

control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit<Headers>(hdr);
    }
}

PNA_NIC<Headers, Metadata, Headers, Metadata>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
