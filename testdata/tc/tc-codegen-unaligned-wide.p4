/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t { bit<48> dst; bit<48> src; bit<16> kind; }
// The wide field in each row starts inside a byte and spans nine bytes.
header wide_t {
    bit<1> a; bit<64> b; bit<7> c;
    bit<7> d; bit<64> e; bit<1> f;
    bit<7> g; bit<58> h; bit<7> i;
    bit<4> j; bit<62> k; bit<6> l;
}
// Byte-aligned copies show the values the parser stored.
header copy_t { bit<64> b; bit<64> e; bit<64> h; bit<64> k; }
struct headers_t { ethernet_t ethernet; wide_t wide; copy_t copy; }
struct metadata_t { bit<8> unused; }

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            0x88b5: parse_wide;
            default: reject;
        }
    }
    state parse_wide {
        pkt.extract(hdr.wide);
        pkt.extract(hdr.copy);
        transition accept;
    }
}
control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    apply {
        hdr.copy.b = hdr.wide.b;
        hdr.copy.e = hdr.wide.e;
        hdr.copy.h = (bit<64>)hdr.wide.h;
        hdr.copy.k = (bit<64>)hdr.wide.k;
        send_to_port((PortId_t)1);
    }
}
control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.wide);
        pkt.emit(hdr.copy);
    }
}
PNA_NIC(Parser(), Ingress(), Deparser()) main;
