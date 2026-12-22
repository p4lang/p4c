/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Named arguments in reverse order, in actions, add_entry and verify.

#include <core.p4>
#include <tc/pna.p4>

const ExpireTimeProfileId_t EXPIRE_TIME_PROFILE_NOW = (ExpireTimeProfileId_t)2;

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header fields_t {
    bit<32> a;
    bit<32> b;
}

struct headers_t {
    ethernet_t ethernet;
    fields_t fields;
}

struct metadata_t {}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        verify(toSignal = error.NoMatch, check = hdr.ethernet.kind != 1);
        pkt.extract(hdr.fields);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action sub(bit<16> x, bit<16> y) {
        hdr.ethernet.kind = x - y;
    }
    action hit(bit<32> p, bit<32> q) {
        hdr.fields.a = p;
        hdr.fields.b = q;
    }
    action miss() {
        add_entry(expire_time_profile_id = EXPIRE_TIME_PROFILE_NOW, action_params = { 32w5, 32w6 },
                  action_name = "hit");
    }

    table default_args {
        key = { hdr.ethernet.kind : exact; }
        actions = { sub; }
        default_action = sub(y = 1, x = 8);
        const entries = { 0 : sub(y = 2, x = 9); }
    }
    table add_on_miss_args {
        key = { hdr.ethernet.src : exact; }
        actions = { @tableonly hit; @defaultonly miss; }
        default_action = miss;
        add_on_miss = true;
    }

    apply {
        default_args.apply();
        add_on_miss_args.apply();
        send_to_port(istd.input_port);
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.fields);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
