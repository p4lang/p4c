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
            a(1);
        }
        default_action = a(d = 3, b = 1);
    }
    table t2 {
        key = {
            x: exact;
        }
        actions = {
            a(b = 1);
            a2(1, y);
        }
        const entries = {
                        1 : a(d = 3, b = 1);
                        2 : a2(e = 5, i = y, d = 4, b = 1);
        }
        default_action = a2(d = 4, b = 1, e = 5, i = y);
    }
    table t3 {
        actions = {
            a2(i = y, b = 1);
        }
        default_action = a2(1, y, f(8w4), 5);
    }
    table t4 {
        my_action = a(d = 3, b = 1);
        my_actions = { a(d = 3, b = 1), a2(i = y, e = 5, b = 1, d = 4) };
        actions = {
            a(1);
            a2(i = y, b = 1);
        }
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
