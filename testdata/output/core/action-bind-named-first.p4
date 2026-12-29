#include <core.p4>

@pure extern bit<8> f(in bit<8> v);
control c(inout bit<8> x, inout bit<8> y) {
    action a(in bit<8> b, bit<8> d) {
        x = x + b + d;
    }
    action a2(in bit<8> b, inout bit<8> i, bit<8> d, bit<8> e) {
        x = x + b + d;
        i = i + e;
    }
    table t1 {
        actions = {
            a(8w1);
        }
        default_action = a(d = 8w3, b = 8w1);
    }
    table t2 {
        key = {
            x: exact @name("x");
        }
        actions = {
            a(b = 8w1);
            a2(8w1, y);
        }
        const entries = {
                        8w1 : a(d = 8w3, b = 8w1);
                        8w2 : a2(e = 8w5, i = y, d = 8w4, b = 8w1);
        }
        default_action = a2(d = 8w4, b = 8w1, e = 8w5, i = y);
    }
    table t3 {
        actions = {
            a2(i = y, b = 8w1);
        }
        default_action = a2(8w1, y, f(8w4), 8w5);
    }
    table t4 {
        my_action = a(d = 8w3, b = 8w1);
        my_actions = { a(d = 8w3, b = 8w1), a2(i = y, e = 8w5, b = 8w1, d = 8w4) };
        actions = {
            a(8w1);
            a2(i = y, b = 8w1);
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        t1.apply();
        t2.apply();
        t3.apply();
        t4.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);
top(c()) main;
