/*
 * SPDX-FileCopyrightText: 2026 SammyRyuga
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../comparison_headers.p4h"

control ControlImpl(inout headers_t hdr, inout metadata_t meta,
                    in pna_main_input_metadata_t istd,
                    inout pna_main_output_metadata_t ostd) {
    action set_dst(@tc_type[] bit<48> dst) {
        hdr.ethernet.dstAddr = dst;
    }

    @nummask[]
    @tc_acl[]
    table route {
        key = {
            hdr.ethernet.srcAddr : exact @tc_type["macaddr", "extra"];
            hdr.ethernet.etherType : ternary @tc_type[value="be16"];
        }
        actions = { set_dst; NoAction; }
    }

    apply { route.apply(); }
}

PNA_NIC(ParserImpl(), ControlImpl(), DeparserImpl()) main;
