/*
 * SPDX-FileCopyrightText: 2027 Abhishek Agarwal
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

struct Headers {
    ethernet_t eth_hdr;
}

struct Meta {}

parser p(packet_in pkt, out Headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract(hdr.eth_hdr);
        transition select(sm.packet_length) {
            14: skip;
            default: accept;
        }
    }
    state skip {
        // The packet has no bytes left, so this only works if the size is 0.
        pkt.advance((bit<32>)hdr.eth_hdr.eth_type << 3);
        transition accept;
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (h.eth_hdr.eth_type == 5) {
            h.eth_hdr.src_addr = 1;
        }
        if (sm.parser_error == error.NoError) {
            h.eth_hdr.dst_addr = 1;
        }
    }
}

control vrfy(inout Headers h, inout Meta m) { apply {} }

control update(inout Headers h, inout Meta m) { apply {} }

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) { apply {} }

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit(h);
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
