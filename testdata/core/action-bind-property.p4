/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Calls in target-specific table properties with the arguments of the action
// list. Later passes change some of these arguments, such as _ and calls to
// functions with default arguments.

#include <core.p4>

extern bit<8> f(in bit<8> i);
extern bit<8> f(in bit<8> i, in bit<8> j);
extern bit<8> g(in bit<8> i, in bit<8> j = 1);
// The control has an action with the same name.
extern bit<8> value(in bit<8> i);
extern bit<8> value(in bit<8> i, in bit<8> j);

struct S {
    bit<8> f;
    bit<8> g;
}
typedef bit<8> byte_t;

control c(inout bit<8> x, inout bit<8> y) {
    action value(in bit<8> b, bit<8> d) {
        x = b + d;
    }
    action array(in bit<8>[2] b) {
        x = b[0];
    }
    action result(out bit<8> b) {
        b = x;
    }
    action pair(in S s, bit<8> d) {
        x = s.f + s.g + d;
    }
    table t1 {
        my_action = value(0x10, 3);
        actions = { value(16); }
    }
    table t2 {
        actions = { array({1, 2}); }
        my_action = array({1, 2});
    }
    table t3 {
        actions = { result(_); }
        my_action = result(_);
    }
    table t4 {
        actions = { value(f(y)); }
        my_action = value(f(y), 3);
    }
    table t5 {
        actions = { value(g(y)); }
        my_actions = { value(g(y), 3), value(g(y), 4) };
    }
    table t6 {
        key = { .value(y) : exact @name("k"); }
        actions = { value(.value(y)); }
        my_action = value(.value(y), 3);
    }
    // default_action also accepts these two.
    table t7 {
        actions = { pair({ f = y, g = 2 }); }
        my_action = pair({ g = 2, f = y }, 3);
    }
    table t8 {
        actions = { value((byte_t)y[3:0]); }
        my_action = value((bit<8>)y[3:0], 3);
    }
    apply {
        t1.apply();
        t2.apply();
        t3.apply();
        t4.apply();
        t5.apply();
        t6.apply();
        t7.apply();
        t8.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);

top(c()) main;
