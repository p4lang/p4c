/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <tc/pna.p4>

const ExpireTimeProfileId_t PROFILE_NOW = (ExpireTimeProfileId_t) 2;

header test_pkt_t {
    bit<8> op;
    @tc_type("ipv4") bit<32> key;
    bit<8> x;
    bit<8> y;
    bit<8> tag;
    bit<48> dstMac;
    @tc_type("macaddr") bit<48> srcMac;
}

struct headers_t {
    test_pkt_t pkt;
}

struct meta_t {
    bit<8> unused;
}

struct tuple_args_t {
    bit<8> f0;
    bit<8> f1;
}

parser Parser(
    packet_in pkt,
    out headers_t hdr,
    inout meta_t meta,
    in pna_main_parser_input_metadata_t istd)
{
    state start {
        pkt.extract(hdr.pkt);
        transition accept;
    }
}

control Ingress(
    inout headers_t hdr,
    inout meta_t meta,
    in pna_main_input_metadata_t istd,
    inout pna_main_output_metadata_t ostd)
{
    action send_nh(@tc_type("macaddr") bit<48> dmac, bit<48> smac) {
        hdr.pkt.srcMac = smac;
        hdr.pkt.dstMac = dmac;
    }

    action send_bits(bit<8> f0, bit<8> f1) {
        hdr.pkt.tag = f0 * 8w10 + f1;
    }

    action default_act() {
        hdr.pkt.tag = 0;
        if (hdr.pkt.op == 8w1) {
            add_entry("send_nh", {hdr.pkt.dstMac, hdr.pkt.srcMac}, PROFILE_NOW);
        } else if (hdr.pkt.op == 8w2) {
            add_entry("send_bits", (tuple_args_t){f1 = hdr.pkt.y, f0 = hdr.pkt.x},
                      PROFILE_NOW);
        } else if (hdr.pkt.op == 8w3) {
            add_entry_if(hdr.pkt.x != 0, "send_bits",
                         (tuple_args_t){f1 = hdr.pkt.y, f0 = hdr.pkt.x}, PROFILE_NOW);
        }
    }

    @tc_acl("CRUS:CRUXP") table flow_tbl {
        key = {
            hdr.pkt.key : exact @tc_type("ipv4");
        }
        actions = {
            send_nh;
            send_bits;
            default_act;
        }
        default_action = default_act();
        size = 16;
        add_on_miss = true;
    }

    apply {
        flow_tbl.apply();
        send_to_port(istd.input_port);
    }
}

control Deparser(
    packet_out pkt,
    inout headers_t hdr,
    in meta_t meta,
    in pna_main_output_metadata_t ostd)
{
    apply {
        pkt.emit(hdr.pkt);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
