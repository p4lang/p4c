/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Compile-time comparisons of struct constants: == / != fold component-wise
// with fields paired by name, and struct members compared with untyped
// literals are compile-time constants. Each result is a separate field so
// folding one comparison cannot hide a failure in another.

struct S {
    bit<8> a;
    bit<16> b;
}

struct N {
    S s;
    bool f;
}

const S s1 = { a = 1, b = 2 };
const S s2 = { a = 1, b = 3 };
const S s1r = { b = 2, a = 1 };
const N n1 = { s = { a = 1, b = 2 }, f = true };
const N n2 = { f = true, s = { b = 2, a = 1 } };
const N n3 = { s = { a = 1, b = 3 }, f = true };

struct Results {
    bool s1_eq_s1;          // true
    bool s1_eq_s2;          // false
    bool s1_ne_s2;          // true
    bool s1_ne_s1;          // false
    bool s1_eq_named;       // true: s1 == { a = 1, b = 2 }
    bool s1_eq_positional;  // false: s1 == { 1, 3 }
    bool n1_eq_n3;          // false
    bool n1_ne_n3;          // true
    bool n1_s_eq_s1;        // true: n1.s == s1
    bool n3_s_eq_s1;        // false: n3.s == s1
    bool s1_eq_reordered;   // true: field order is irrelevant
    bool s1_ne_reordered;   // false
    bool n1_eq_reordered;   // true: nested structs, reordered fields
    bool a_eq_1;            // true: struct member compared with untyped literal
    bool eq_1_a;            // true
    bool b_ne_3;            // true
    bool a_lt_5;            // true
    bool a_gt_1;            // false
    bool a_ge_2;            // false
    bool nested_le_and_flag;  // true: n1.s.b <= 2 && n1.f
}

control c(out Results r);
package top(c _c);

control test(out Results r) {
    apply {
        r.s1_eq_s1 = s1 == s1;
        r.s1_eq_s2 = s1 == s2;
        r.s1_ne_s2 = s1 != s2;
        r.s1_ne_s1 = s1 != s1;
        r.s1_eq_named = s1 == { a = 1, b = 2 };
        r.s1_eq_positional = s1 == { 1, 3 };
        r.n1_eq_n3 = n1 == n3;
        r.n1_ne_n3 = n1 != n3;
        r.n1_s_eq_s1 = n1.s == s1;
        r.n3_s_eq_s1 = n3.s == s1;
        r.s1_eq_reordered = s1 == s1r;
        r.s1_ne_reordered = s1 != s1r;
        r.n1_eq_reordered = n1 == n2;
        r.a_eq_1 = s1.a == 1;
        r.eq_1_a = 1 == s1.a;
        r.b_ne_3 = s1.b != 3;
        r.a_lt_5 = s1.a < 5;
        r.a_gt_1 = s1.a > 1;
        r.a_ge_2 = s1.a >= 2;
        r.nested_le_and_flag = n1.s.b <= 2 && n1.f;
    }
}

top(test()) main;
