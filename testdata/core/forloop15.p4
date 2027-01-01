/*
 * SPDX-FileCopyrightText: 2026 Khant Nandeesh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Values from before the loop must not be used after a slice, index or out argument write.

extern void get(out bit<16> x);

control c(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n) {
    apply {
        a = 100;
        b = 200;
        s[0] = 300;
        for (bit<8> i = 0; i < 2; i = i + 1) {
            a[7:0] = a[7:0] - 2;
            s[n] = s[0] - b;
            get(b);
        }
    }
}

control C(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n);
package top(C _c);

top(c()) main;
