/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

bit<32> fun(in ethernet_t var) {
    return 0;
}

control ingress() {
    table tb1 {
        key = { }
        actions = { }
    }
    table tb2 {
        key = { }
        actions = { }
    }
    table tb {
        key = {
            fun({dstAddr = (tb1.apply().hit ? 0 : 48w1),
                 srcAddr = (tb2.apply().hit ? 0 : 48w1)}): exact @name("abc");
        }
        actions = { }
    }
    apply {
        tb.apply();
    }
}

control C();
package P(C c);
P(ingress()) main;
