/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern E {
    E();
    abstract T f<T>(in T a);
}

extern F {
    F();
    abstract T g<T>();
}

parser MyParser0() {
    E() ee = {
        bit<8> f(in bit<8> a) { return a; }
    };
    F() ff = {
        bit<4> g() { return 0; }
    };
    state start { transition accept; }
}
