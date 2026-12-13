// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

struct eth_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

bit<32> fun(in eth_t var) {
    return 0;
}

control ingress() {
    action a() {}

    table tb1 {
        key = {}
        actions = { a; }
    }

    table tb2 {
        key = {}
        actions = { a; }
    }

    table tb {
        key = {
            fun({dstAddr = (tb1.apply().hit ? 48w0 : 48w1),
                 srcAddr = (tb2.apply().hit ? 48w0 : 48w1)}): exact @name("abc");
        }
        actions = { a; }
    }

    apply {
        tb.apply();
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
