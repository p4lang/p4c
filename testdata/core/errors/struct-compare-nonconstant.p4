/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// v is a runtime value, so v.a == 1 is not a compile-time constant even
// though the struct initializer is constant.

struct S {
    bit<8> a;
}

control c(out bool o);
package top(c _c);

control test(out bool o) {
    apply {
        S v = { a = 1 };
        const bool r = v.a == 1;
        o = r;
    }
}

top(test()) main;
