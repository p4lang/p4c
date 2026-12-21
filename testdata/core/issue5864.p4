/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

header H {
    bit<8> x;
}

header_union HU {
    H a;
    H b;
}

struct Headers {
    HU[1] stack;
}

control C(inout Headers h);
package Main(C c);

control c(inout Headers h) {
    apply {
        if (h.stack[0].a.isValid()) {
            h.stack[0].a.x = 8w2;
        }
        if (h.stack[0].b.isValid()) {
            h.stack[0].a.x = 8w3;
        }
    }
}

Main(c()) main;
