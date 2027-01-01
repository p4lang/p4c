// SPDX-FileCopyrightText: 2026 Anant Kumar
//
// SPDX-License-Identifier: Apache-2.0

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
struct Metadata {}

parser MainParser(packet_in pkt, out Headers hdr, inout Metadata meta,
                  in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.h);
        transition accept;
    }
}
control PreControl(in Headers hdr, inout Metadata meta,
                   in pna_pre_input_metadata_t istd,
                   inout pna_pre_output_metadata_t ostd) {
    apply {}
}
control MainControl(inout Headers hdr, inout Metadata meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    apply {
        H[1] s = { { hdr.h.b, 1 } };
        hdr.g = s[0];
        // Assigning a local copy must not change hdr.h.
        H l = hdr.h;
        H[1] u = { { hdr.h.a, 5 } };
        if (hdr.h.b == 2) {
            l = u[0];
        }
        hdr.k.setValid();
        hdr.k.a = l.a;
        hdr.k.b = 7;
        // Swapping the fields needs a copy of them.
        H[1] t = { { hdr.h.b, hdr.h.a } };
        hdr.h = t[0];
        send_to_port((PortId_t)0);
    }
}
control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta,
                     in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr);
    }
}

PNA_NIC(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
