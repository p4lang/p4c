/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H h;
    bit<8> c;
}

const H h = { 1, 2 };
const S s = { { 3, 4 }, 5 };

control C(inout bit<8> x, inout bool b, in H[2] st) {
    action a() {
    }
    table t {
        key = {
            h.isValid(): exact @name("valid");
        }
        actions = {
            a;
        }
    }
    apply {
        if (h.isValid()) {
            t.apply();
        }
        b = b && s.h.isValid();
        h.isValid();
        // The comparison checks the validity of each header.
        b = b || st == (H[2]){ { 6, 7 }, { 8, 9 } };
        x = h.a + s.h.b;
    }
}

control CT(inout bit<8> x, inout bool b, in H[2] st);
package Top(CT c);

Top(C()) main;
