// SPDX-FileCopyrightText: 2026 Anant Kumar
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <pna.p4>

header H {
    bit<8> a;
    bit<8> b;
}
struct Headers { H h; }

bit<8> inc(in bit<8> x) {
    return x + 1;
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
    // The function call in the initializer makes the frontend build the
    // header in a temporary and copy it into local.h, a copy between two
    // local headers.
    Headers local = { { inc(hdr.h.a), 2 } };
    apply {
        hdr.h.a = local.h.b;
        hdr.h.b = local.h.a;
        send_to_port((PortId_t)1);
    }
}
control MainDeparser(packet_out pkt, in Headers hdr, in Metadata meta,
                     in pna_main_output_metadata_t ostd) {
    apply { pkt.emit(hdr); }
}
PNA_NIC(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
