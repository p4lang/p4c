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
    @tc_type("ipv4") bit<32> target;
    @tc_type("ipv4") bit<32> value;
    @tc_type("ipv4") bit<32> status;
    bit<8> tag;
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

struct learn_params_t {
    @tc_type("ipv4") bit<32> value;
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
    action learn(@tc_type("ipv4") bit<32> value) {
        hdr.pkt.tag = 8w1;
        hdr.pkt.value = value;
    }

    action default_act() {
        if (hdr.pkt.op == 8w1) {
            hdr.pkt.status =
                (bit<32>)add_entry("learn", {hdr.pkt.value}, PROFILE_NOW);
            hdr.pkt.tag = 8w10;
        } else if (hdr.pkt.op == 8w2) {
            key_t k = {key = hdr.pkt.target};
            learn_params_t params = {value = 32w0};
            ReadEntryStatus_t rs = read_entry_by_key(k, "learn", params);
            WriteEntryStatus_t ws = write_entry_by_key(
                k, "learn", (learn_params_t){value = hdr.pkt.value}, PROFILE_NOW);
            SetEntryExpireStatus_t es = set_entry_expire_time_by_key(k, PROFILE_NOW);
            hdr.pkt.tag = 8w20;
            hdr.pkt.value = params.value;
            hdr.pkt.status = (bit<32>)rs | ((bit<32>)ws << 8) | ((bit<32>)es << 16);
        } else if (hdr.pkt.op == 8w5) {
            /* The ignored status still updates the out parameter. */
            key_t k = {key = 32w10};
            learn_params_t params = {value = 32w0};
            read_entry_by_key(k, "learn", params);
            hdr.pkt.tag = 8w50;
            hdr.pkt.value = params.value;
            hdr.pkt.status = 32w0;
        } else if (hdr.pkt.op == 8w4) {
            key_t k = {key = 32w10};
            learn_params_t params = {value = 32w0};
            ReadEntryStatus_t rs = read_entry_by_key(k, "learn", params);
            WriteEntryStatus_t ws = write_entry_by_key(
                k, "learn", (learn_params_t){value = hdr.pkt.value + 32w1}, PROFILE_NOW);
            SetEntryExpireStatus_t es = set_entry_expire_time_by_key(k, PROFILE_NOW);
            hdr.pkt.tag = 8w40;
            hdr.pkt.value = params.value;
            hdr.pkt.status = (bit<32>)rs | ((bit<32>)ws << 8) | ((bit<32>)es << 16);
        }
    }

    @tc_acl("CRUS:CRUXP") table keyed_tbl {
        key = {
            hdr.pkt.key : exact @tc_type("ipv4") @name("key");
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
        keyed_tbl.apply();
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
