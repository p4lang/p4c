/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

type bit<8> T;

struct G<X> {
    X f;
}

extern void sink<X>(in X x);

control C(in bit<1> b, in bit<8> k) {
    G<bit<8>> v = { f = 1 };

    action a(in bool e, in G<bit<8>> s) {
        sink(e);
        sink(s);
    }

    action c(in T e) {
        sink(e);
    }

    table t {
        actions = { a((bool)b, (G<bit<8>>)v); }
        default_action = a((bool)b, (G<bit<8>>)v);
    }

    table u {
        key = { k : exact; }
        actions = { c((T)0); }
        const entries = {
            1 : c((T)0);
        }
    }

    apply {
        t.apply();
        u.apply();
    }
}

control CT(in bit<1> b, in bit<8> k);
package P(CT c);
P(C()) main;
