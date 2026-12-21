/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header H {
    bit<8> x;
}

struct S {
    H      h;
    bit<8> b;
}

extern Virtual {
    Virtual();
    abstract bit<8> f(in bit<8> v);
    bit<8> run(in bit<8> v);
}

control C(inout bit<8> y) {
    // Implementations of abstract methods are never inlined.
    Virtual() impl = {
        bit<8> f(in bit<8> v) {
            S s;
            s.h.setValid();
            s.h.x = v;
            s.b = 1;
            return s.h.x + s.b;
        }
    };
    apply {
        y = impl.run(y);
    }
}

control CT(inout bit<8> y);
package Top(CT c);

Top(C()) main;
