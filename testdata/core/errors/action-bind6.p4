/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

control c(inout bit<8> x, inout bit<8> y) {
    action a(in bit<24> b) {
        x = b[23:16];
    }
    table t {
        key = { x : exact; }
        actions = { a(8w1 ++ y ++ 8w0); NoAction; }
        default_action = NoAction;
        const entries = {
            1 : a(4w1 ++ y ++ 12w0);  // error: different widths
        }
    }
    apply {
        t.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);

top(c()) main;
