/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

bit<8> f(in bool x, in bool y) {
    return 0;
}

control C() {
    table tb1 {
        actions = { }
    }
    table tb2 {
        actions = { }
    }

    action a(in bit<8> v) {}

    table tb {
        actions = { a(f(tb1.apply().hit, tb2.apply().hit)); }
    }

    apply {
        tb.apply();
    }
}

control CT();
package P(CT c);
P(C()) main;
