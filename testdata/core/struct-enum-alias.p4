/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Struct constants with serializable enum fields compare by the underlying
// enum values, so distinct members sharing a value compare equal.

enum bit<8> E { A = 1, B = 1, C = 2 }
enum int<8> F { X = -1, Y = -1, Z = 2 }

struct S { E f; }
struct T { F g; }

const S a = { f = E.A };
const S b = { f = E.B };
const S c3 = { f = E.C };
const T x = { g = F.X };
const T y = { g = F.Y };

control c(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq);
package top(c _c);

control test(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq) {
    apply {
        eq = a == b;       // true: E.A and E.B both have value 1
        ne = a != b;       // false
        neq = a != c3;     // true: values 1 and 2 differ
        seq = E.A == E.B;  // true: direct serializable enum comparison
        ieq = x == y;      // true: F.X and F.Y both have value -1
    }
}

top(test()) main;
