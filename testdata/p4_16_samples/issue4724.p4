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

extern void foo(inout bit<2> a);

control ingress() {
    apply {
        bit<2> x = c + 2;
        foo(x);
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
