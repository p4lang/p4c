/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}
struct headers_t {
    ethernet_t ethernet;
}
// Larger than a pointer: taking the address of the metadata pointer would
// also read beyond the pointer variable.
struct metadata_t {
    bit<32> a;
    bit<64> b;
}

struct local_digest_t {
    bit<32> a;
    bit<64> b;
}

parser Parser(packet_in packet, out headers_t hdr, inout metadata_t user_meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract(hdr.ethernet);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t user_meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    apply {
        user_meta.a = 0x11223344;
        user_meta.b = 0x5566778899aabbcc;
        send_to_port(istd.input_port);
    }
}

control Deparser(packet_out packet, inout headers_t hdr, in metadata_t user_meta,
                 in pna_main_output_metadata_t ostd) {
    Digest<metadata_t>() digest_inst;
    Digest<local_digest_t>() local_inst;
    apply {
        local_digest_t local_digest;
        local_digest.a = user_meta.a;
        local_digest.b = user_meta.b;
        digest_inst.pack(user_meta);
        local_inst.pack(local_digest);
        packet.emit(hdr.ethernet);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
