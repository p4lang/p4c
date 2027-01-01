/*
 * SPDX-FileCopyrightText: 2026 Khant Nandeesh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// An action called in a loop must not get a value from before the loop if the loop changes it.

control c(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r) {
    bit<16> j;
    action add_v() {
        r = r + v;
        v = 0;
    }
    action add_j() {
        r = r + j;
    }
    action add_w() {
        r = r + w;
        w = 0;
    }
    action add_k() {
        r = r + k;
    }
    apply {
        v = 4;
        w = 4;
        k = 4;
        j = 0;
        for (; j < 3; j = j + 1) {
            add_v();
            add_j();
            // The loop does not change k, so its value can still be used.
            add_k();
        }
        for (bit<8> i in 8w0 .. 8w2) {
            add_w();
        }
    }
}

control C(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r);
package top(C _c);

top(c()) main;
