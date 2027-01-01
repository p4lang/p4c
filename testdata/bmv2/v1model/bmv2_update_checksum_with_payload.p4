/*
 * SPDX-FileCopyrightText: 2022 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<32> a;
}

struct headers {
    ethernet_t eth_hdr;
    H h;
}

struct Meta {}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        transition parse_hdrs;
    }
    state parse_hdrs {
        pkt.extract(hdr.eth_hdr);
        pkt.extract(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (h.h.isValid() && h.h.a == 0x00004444) {
            h.eth_hdr.eth_type = 0xBBBB;
            // The checksum only covers the payload that is left after truncation.
            truncate(20);
        }
    }
}

control vrfy(inout headers h, inout Meta m) { apply {} }

control update(inout headers h, inout Meta m) {
    apply {
        update_checksum_with_payload(true,
            {h.eth_hdr.dst_addr, h.eth_hdr.src_addr, h.eth_hdr.eth_type},
            h.h.a, HashAlgorithm.csum16);
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit(h.eth_hdr);
        pkt.emit(h.h);
    }
}
V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
