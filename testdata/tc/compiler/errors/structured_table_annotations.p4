/*
 * SPDX-FileCopyrightText: 2026 SammyRyuga
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../comparison_headers.p4h"

control ControlImpl(inout headers_t hdr, inout metadata_t meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    // The backend used to read only the first argument of each annotation.
    @nummask[64, 32]
    @tc_acl["RUS:RXP", "extra"]
    table route {
        key = { hdr.ethernet.srcAddr : ternary @tc_type["macaddr"]; }
        actions = { NoAction; }
    }

    apply { route.apply(); }
}

PNA_NIC(ParserImpl(), ControlImpl(), DeparserImpl()) main;
