// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

enum bit<2> e {
    e0 = 0,
    e1 = 1,
    e2 = 2,
    e3 = 3
}

const bit<2> c = e.e0;
const bit<2> d = e.e2;

extern void foo(inout bit<2> a);

control ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut) {
    apply {
        bit<2> noOverflow = c + 2;
        bit<2> overflow = d + 2;
        foo(noOverflow);
        noOverflowOut = noOverflow;
        overflowOut = overflow;
    }
}

control Ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut);
package top(Ingress ig);
top(ingress()) main;
