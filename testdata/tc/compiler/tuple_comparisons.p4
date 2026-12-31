/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "comparison_headers.p4h"

control ControlImpl(inout headers_t hdr, inout metadata_t meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    apply {
        tuple<bit<16>, bit<32>> source = { hdr.ethernet.etherType, hdr.ethernet.srcAddr[31:0] };
        tuple<bit<16>, bit<32>> destination = { 0x0800, hdr.ethernet.dstAddr[31:0] };
        if (source == destination) {
            hdr.ethernet.etherType = 0x0806;
        }
        // The call moves the first list to a temporary variable.
        if ({ hdr.ethernet.etherType, 32w1 } == { skb_get_protocol(), skb_get_mark() }) {
            hdr.ethernet.etherType = 0x88cc;
        }
        if (source != { 16w0x0806, 32w1 }) {
            send_to_port(istd.input_port);
        } else {
            drop_packet();
        }
    }
}

PNA_NIC(ParserImpl(), ControlImpl(), DeparserImpl()) main;
