/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H[2] st;
    bit<8> c;
}

const H invalid = {#};
const H[2] st = { { 1, 2 }, { 3, 4 } };
const H[2] partial = { { 5, 6 }, ... };
const S s = { { { 7, 8 }, { 9, 10 } }, 11 };

control C(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b) {
    apply {
        x = st[1].b + s.st[0].a + s.c;
        x = x + st[i].a;
        b = h == invalid;
        h = invalid;
        hs = st;
        hs[1] = partial[1];
    }
}

control CT(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b);
package Top(CT c);

Top(C()) main;
