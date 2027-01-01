/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <tc/pna.p4>

/* A learned parameter wider than 64 bits has no C integer type, so both the
 * action value and the caller's storage keep it as a byte array.  The store
 * that puts it into an entry therefore has to read the value out and copy it
 * in rather than assign one array to another. */

header ethernet_t {
    bit<32> key;
    bit<128> wide_a;
    bit<128> wide_b;
}
struct headers_t { ethernet_t ethernet; }

struct metadata_t { bit<8> stage; }

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action restore(bit<128> wide_a, bit<128> wide_b) {
        hdr.ethernet.wide_a = wide_a;
        hdr.ethernet.wide_b = wide_b;
        send_to_port(istd.input_port);
    }
    action learn() {
        add_entry("restore", {hdr.ethernet.wide_a, hdr.ethernet.wide_b},
                  (ExpireTimeProfileId_t)2);
    }
    table saved {
        key = { hdr.ethernet.key : exact @name("key"); }
        actions = { @tableonly restore; @defaultonly learn; }
        const default_action = learn;
        size = 8;
        add_on_miss = true;
    }
    apply { saved.apply(); }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply { pkt.emit(hdr.ethernet); }
}
PNA_NIC(Parser(), Ingress(), Deparser()) main;
