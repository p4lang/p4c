/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <tc/pna.p4>
#include <tc/pna_ext_keyed_entry.p4>

const ExpireTimeProfileId_t PROFILE_NOW = (ExpireTimeProfileId_t) 2;

header test_pkt_t {
    bit<8> op;
    @tc_type("ipv4") bit<32> key;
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

struct key_t {
    @tc_type("ipv4") bit<32> key;
}

struct mac_args_t {
    bit<48> netMac;
    bit<48> plainMac;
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
    action learn(@tc_type("macaddr") bit<48> netMac, bit<48> plainMac) {
        hdr.pkt.srcMac = netMac;
        hdr.pkt.dstMac = plainMac;
    }

    action default_act() {
        hdr.pkt.tag = 0;
        if (hdr.pkt.op == 8w1) {
            add_entry("learn", {hdr.pkt.srcMac, hdr.pkt.dstMac}, PROFILE_NOW);
        } else if (hdr.pkt.op == 8w2) {
            key_t k = {key = 32w10};
            WriteEntryStatus_t ws = write_entry_by_key(
                k, "learn",
                (mac_args_t){netMac = 48w0x112233445566,
                             plainMac = 48w0xa1b2c3d4e5f6},
                PROFILE_NOW);
            mac_args_t r = {netMac = 48w0, plainMac = 48w0};
            ReadEntryStatus_t rs = read_entry_by_key(k, "learn", r);
            hdr.pkt.srcMac = r.netMac;
            hdr.pkt.dstMac = r.plainMac;
            hdr.pkt.tag = 8w2 | ((bit<8>)ws << 2) | ((bit<8>)rs << 4);
        }
    }

    @tc_acl("CRUS:CRUXP") table flow_tbl {
        key = {
            hdr.pkt.key : exact @tc_type("ipv4");
        }
        actions = {
            learn;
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
