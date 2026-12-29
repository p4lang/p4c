/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Calls in target-specific table properties that do not have the arguments of
// the action list.

#include <core.p4>

extern bit<8> f(in bit<8> i);
extern bit<8> f(in bit<8> i, in bit<8> j);
extern bit<8> g(in bit<8> i);
extern bit<8> h<T>(in T t);

struct S1 {
    bit<8> b;
}
struct S2 {
    bit<8> b;
}

control c(inout bit<8> x, inout bit<8> y) {
    action a(inout bit<8> b, bit<8> d) {
        b = d;
    }
    action wide(in bit<24> b) {
        x = b[23:16];
    }
    action with_default(in bit<8> b = 2) {
        x = b;
    }
    action value(in bit<8> b) {
        x = b;
    }
    // The property comes before the action list that binds b.
    table t1 {
        my_action = a(y, 0);  // error: different variable
        actions = { a(x); }
    }
    table t2 {
        actions = { wide(8w1 ++ y ++ 8w0); }
        my_action = wide(4w1 ++ y ++ 12w0);  // error: different widths
    }
    table t3 {
        actions = { with_default(1); }
        my_actions = { with_default(1), with_default() };  // error: no argument in the second call
    }
    table t4 {
        actions = { value(f(x)); }
        my_actions = { value(f(x, 1)), value(g(x)) };  // error: different functions
    }
    table t5 {
        actions = { value(h((S1){ b = x })); }
        my_action = value(h((S2){ b = x }));  // error: different structs
    }
    table t6 {
        actions = { value(h((list<bit<8>>){})); }
        my_action = value(h((list<bit<16>>){}));  // error: different lists
    }
    apply {
        t1.apply();
        t2.apply();
        t3.apply();
        t4.apply();
        t5.apply();
        t6.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);

top(c()) main;
