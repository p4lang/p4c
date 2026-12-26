/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

T f<T>(in T x) {
    return x;
}

void __() {
    f(f(1w0));
}

struct S<T> {
    T val;
}

U wrap<U>(in S<U> s) {
    return f(s).val;
}

bit<8> nonGeneric(in bit<8> x) {
    return f(f(x));
}

U g<U>(in U x) {
    bit<1> b = f(f(1w0));
    S<U> s = { f(x) };
    if (b == 1w0) {
        return wrap(s);
    }
    return f(x);
}

action top_act(inout bit<8> x) {
    x = x + f(f(8w1));
}

extern Helper {
    Helper();
    abstract bit<8> compute(in bit<8> v);
}

control C(inout bit<8> out8) {
    Helper() h = {
        bit<8> compute(in bit<8> v) {
            return f(f(v));
        }
    };

    action local_act(inout bit<8> x) {
        x = x + f(f(8w1));
    }

    apply {
        bit<1> b = f(f(1w0));
        out8 = out8 + (bit<8>)b;
        out8 = out8 + f(f(f(8w1)));
        out8 = out8 + nonGeneric(f(8w2));
        out8 = out8 + g(8w3);
        top_act(out8);
        local_act(out8);
        out8 = out8 + h.compute(8w4);
    }
}

control Proto(inout bit<8> out8);
package Top(Proto p);
Top(C()) main;
