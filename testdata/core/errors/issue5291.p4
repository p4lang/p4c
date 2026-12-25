/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

typedef bit<16> etype_t;
typedef bit<48> EthernetAddress;

header ethernet_h {
    EthernetAddress src_addr;
    etype_t ether_type;
}

struct headers_t {
    ethernet_h ethernet;
}

struct metadata_t {}

control ingressImpl(inout headers_t hdr, inout metadata_t umd, inout standard_metadata_t stdmeta)() {
    action a_params(bit<32> param) {}

    table t {
        key = {
            hdr.ethernet.src_addr : exact;
            hdr.ethernet.ether_type : ternary;
        }
        actions = {
            a_params;
        }
        a_params = "a_params";
        entries = {
            (2, 4481) : a_params(2);
        }
    }

    apply { t.apply(); }
}
