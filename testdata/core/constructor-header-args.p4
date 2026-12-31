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
    H h;
    bit<8> c;
}

struct G<T> {
    T t;
}

control Inner(inout bit<8> x)(H h, H[2] st, S s, G<bit<8>> g) {
    apply {
        x = x + h.a + st[1].b;
        x = x - st[x].a + s.h.b + s.c + g.t;
        H[2] copy;
        copy = st;
        x = x + copy[0].a;
    }
}

control C(inout bit<8> x)(H h) {
    Inner(h, { { 1, 2 }, { 3, 4 } }, { { 5, 6 }, 7 }, { 8 }) i1;
    Inner(g = { 9 }, s = { { 10, 11 }, 12 }, st = { { 13, 14 }, { 15, 16 } }, h = { 17, 18 }) i2;
    apply {
        i1.apply(x);
        i2.apply(x);
    }
}

control CT(inout bit<8> x);
package Top(CT c);

Top(C({ 19, 20 })) main;
