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
    H h;
    H g;
}
struct Metadata {}

parser MainParser(packet_in pkt, out Headers hdr, inout Metadata meta,
                  in pna_main_parser_input_metadata_t istd) {
    H[2] p;
    state start {
        pkt.extract(p.next);
        pkt.extract(p.next);
        hdr.h = p[0];
        hdr.g = p[1];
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
        // A local header stack is kept with the headers, like a local header.
        H[2] s;
        s[0] = hdr.h;
        s[1] = hdr.g;
        s[0].a = s[0].a + 1;
        hdr.g = s[0];
        hdr.h = s[1];
        send_to_port((PortId_t)1);
    }
}
control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta,
                     in pna_main_output_metadata_t ostd) {
    apply { pkt.emit(hdr); }
}
PNA_NIC(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
