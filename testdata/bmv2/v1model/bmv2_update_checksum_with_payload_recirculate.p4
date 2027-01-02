/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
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

struct Meta {
    @field_list(0)
    bool is_recirculated;
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract(hdr.eth_hdr);
        // The first pass only peeks at the first half of the next header.
        transition select(m.is_recirculated, pkt.lookahead<bit<16>>()) {
            (true, _): parse_h;
            default: accept;
        }
    }
    // The checksum of the first pass covers this header as payload.
    state parse_h {
        pkt.extract(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (h.h.isValid() && h.h.a == 0x11223344) {
            h.eth_hdr.src_addr = 0xBBBB;
        }
    }
}

control vrfy(inout headers h, inout Meta m) { apply {} }

control update(inout headers h, inout Meta m) {
    apply {
        update_checksum_with_payload(!h.h.isValid(),
            {h.eth_hdr.dst_addr, h.eth_hdr.src_addr},
            h.eth_hdr.eth_type, HashAlgorithm.crc16);
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (!m.is_recirculated) {
            m.is_recirculated = true;
            recirculate_preserving_field_list(0);
        }
    }
}

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit(h.eth_hdr);
        pkt.emit(h.h);
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
