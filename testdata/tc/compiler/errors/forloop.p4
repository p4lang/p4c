/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../comparison_headers.p4h"

control ControlImpl(inout headers_t hdr, inout metadata_t meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    apply {
        bit<32> sum = 0;
        for (bit<32> i = 0; i < 3; i = i + 1) {
            sum = sum + i;
        }
        if (sum == 3 && istd.parser_error == error.NoError) {
            send_to_port(istd.input_port);
        } else {
            drop_packet();
        }
    }
}

PNA_NIC(ParserImpl(), ControlImpl(), DeparserImpl()) main;
