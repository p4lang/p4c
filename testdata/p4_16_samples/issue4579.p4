// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    return x;
}

control c(inout bit<8> y) {
    apply {
        bit<8> x = 1;
        switch (f(x)) {
            0: {
                y = 0;
            }
            default: {
                y = f(x);
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
