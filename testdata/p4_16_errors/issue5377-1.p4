/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern register<T> {
    register(bit<32> size);
}
parser P<T>(in T x);

struct G<T> {
    T t;
}

header H {
    register<bit<32>> r;
}

header_union U {
    register<bit<32>> r;
}

struct S {
    G<register<bit<32>>> g;
    P<bit<8>> p;
}
