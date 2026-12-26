// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

enum bit<4> E { A = 2, B = 3 }
const bit<4> x = E.A;
const bit<4> z = E.B;
const bool different = x != z;
const bool mixed = x != E.B;
const bit<4> shifted = 4w1 << x;

control C(inout bool a, inout bit<4> b, inout bool c) {
    apply {
        a = different;
        b = shifted;
        c = mixed;
    }
}
control I(inout bool a, inout bit<4> b, inout bool c);
package P(I c);
P(C()) main;
