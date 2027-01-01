/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

struct Inner {
    bit<8> f;
}

struct Outer {
    Inner i;
}

extern Outer get();

control C(inout Outer o, out bit<8> x) {
    apply {
        // This assigns the whole result.
        o = get();
        x = get().i.f;
    }
}

control CT(inout Outer o, out bit<8> x);
package Top(CT c);

Top(C()) main;
