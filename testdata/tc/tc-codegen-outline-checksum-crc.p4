/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t { bit<48> dst; bit<48> src; bit<16> kind; }
header tail_t { bit<8> value; }
struct headers_t { ethernet_t ethernet; tail_t tail; }
struct metadata_t { bit<16> crc; }

// A parser-local Checksum<W>(algo) instance is a specialized type, so the
// declaration has to be named by its base type. It lives entirely inside the
// outlined region, so the helper declares and registers its own copy.
parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    Checksum<bit<16>>(PNA_HashAlgorithm_t.CRC16) ck;

    state start {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            0x88b5: parse_crc;
            default: reject;
        }
    }
    state parse_crc {
        pkt.extract(hdr.tail);
        ck.clear();
        ck.update(hdr.ethernet.kind);
        meta.crc = ck.get();
        transition accept;
    }
}
control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    apply {
        if (istd.parser_error != error.NoError) { drop_packet(); return; }
        send_to_port((PortId_t)1);
    }
}
control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.tail);
    }
}
PNA_NIC(Parser(), Ingress(), Deparser()) main;
