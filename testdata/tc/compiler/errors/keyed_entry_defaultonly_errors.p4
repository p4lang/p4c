/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <tc/pna.p4>
#include <tc/pna_ext_keyed_entry.p4>

header test_pkt_t {
    @tc_type("ipv4") bit<32> key;
}

struct headers_t { test_pkt_t pkt; }
struct meta_t { bit<8> stage; }

struct key_t {
    @tc_type("ipv4") bit<32> key;
}

struct args_t {
    bit<8> value;
}

parser Parser(packet_in pkt, out headers_t hdr, inout meta_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.pkt);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout meta_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action restricted(bit<8> value) {
        meta.stage = value;
    }

    action default_act() {
        key_t k = {key = hdr.pkt.key};
        write_entry_by_key(k, "restricted", (args_t){value = 8w1},
                           (ExpireTimeProfileId_t) 2);
    }

    @tc_acl("CRUS:CRUXP") table keyed_tbl {
        key = {
            hdr.pkt.key : exact @tc_type("ipv4");
        }
        actions = {
            @defaultonly restricted;
            default_act;
        }
        default_action = default_act();
        size = 16;
    }

    apply {
        keyed_tbl.apply();
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in meta_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.pkt);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
