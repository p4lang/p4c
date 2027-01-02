/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <ebpf_model.p4>
#include <core.p4>

#include "ebpf_headers.p4"

struct Headers_t {
    Ethernet_h ethernet;
    IPv4_h     ipv4;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            16w0x800 : ip;
            default : reject;
        }
    }

    state ip {
        p.extract(headers.ipv4);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    action Reject() {
    }

    table Check_src_ip {
        key = { headers.ipv4.srcAddr : exact; }
        actions = { Reject; NoAction; }
        implementation = hash_table(1024);
        const default_action = NoAction;
    }

    apply {
        if (headers.ipv4.isValid()) {
            bit<32> sum = 0;
            for (bit<32> i = 0; i < 3; i = i + 1) {
                switch (Check_src_ip.apply().action_run) {
                    Reject: { sum = sum + 1; }
                    NoAction: { break; }
                }
                sum = sum + 1;
            }
            pass = (sum == 0);
        } else {
            pass = false;
        }
    }
}

ebpfFilter(prs(), pipe()) main;
