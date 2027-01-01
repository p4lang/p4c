/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// default_action and entries with the arguments of the action list. Comparing
// these kinds of expressions crashed the compiler or was an error.

#include <core.p4>

extern bit<8> f(in bit<8> i);
extern bit<8> f(in bit<8> i, in bit<8> j);

struct S {
    bit<8> f;
    bit<8> g;
}

control c(inout bit<8> x, inout bit<8> y) {
    action value(in bit<8> b, bit<8> d) {
        x = b + d;
    }
    action array(in bit<8>[2] b) {
        x = b[0];
    }
    action pair(in S s) {
        x = s.f + s.g;
    }
    table overloaded {
        key = { y : exact; }
        actions = { value(f(y)); }
        default_action = value(.f(y), 3);
        const entries = {
            1 : value(f(y), 4);
        }
    }
    table array_argument {
        actions = { array({1, 2}); }
        default_action = array({1, 2});
    }
    table default_fields {
        actions = { pair({ f = y, ... }); }
        default_action = pair({ f = y, ... });
    }
    apply {
        overloaded.apply();
        array_argument.apply();
        default_fields.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);

top(c()) main;
