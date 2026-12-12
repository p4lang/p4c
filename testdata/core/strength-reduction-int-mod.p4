/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

// Strength reduction must not replace % on int with a mask, since & is not
// defined on int.

bool f(int a) {
    return a % 8 == 0;
}

control C(inout bit<8> x);
package P(C c);
control CImpl(inout bit<8> x)(int n) {
    apply {
        if (n % 8 == 0) {
            x = 1;
        }
        if (f(n)) {
            x = x + 1;
        }
        x = x + (bit<8>)(n % 4);
    }
}
P(CImpl(16)) main;
