// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <dpdk/pna.p4>

header eth_h {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}

struct header_t {
    eth_h eth;
}

struct metadata_t {}

parser MainParser(packet_in pkt, out header_t hdr, inout metadata_t meta,
                  in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.eth);
        transition accept;
    }
}

control PreControl(in header_t hdr, inout metadata_t meta,
                   in pna_pre_input_metadata_t istd, inout pna_pre_output_metadata_t ostd) {
    apply {}
}

control MainControl(inout header_t hdr, inout metadata_t meta,
                    in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    action forward(PortId_t port) {
        send_to_port(port);
    }

    action drop() {
        drop_packet();
    }

    table forwarding {
        key = {
            hdr.eth.dst_addr: exact;
        }
        actions = {
            forward;
            drop;
        }
        const default_action = drop();
        const entries = {
            0x020000000000 : forward((PortId_t) 0);
            0x020000000001 : forward((PortId_t) 1);
        }
    }

    apply {
        forwarding.apply();
    }
}

control MainDeparser(packet_out pkt, in header_t hdr, in metadata_t meta,
                     in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr);
    }
}

PNA_NIC(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
