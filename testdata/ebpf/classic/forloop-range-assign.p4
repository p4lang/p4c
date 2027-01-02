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
    apply {
        if (headers.ipv4.isValid()) {
            bit<32> sum = 0;
            for (bit<8> a in 8w1 .. 8w3) {
                sum = sum + (bit<32>)a;
                if (a == 1) { a = 2; }
                sum = sum + (bit<32>)a;
            }
            pass = (sum == 13);
        } else {
            pass = false;
        }
    }
}

ebpfFilter(prs(), pipe()) main;
