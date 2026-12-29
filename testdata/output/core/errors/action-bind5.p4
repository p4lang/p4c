#include <core.p4>

extern bit<8> f(in bit<8> i, in bit<8> j);
control c(inout bit<8> x, inout bit<8> y) {
    action a(in bit<8> b, bit<8> d) {
        x = b + d;
    }
    table t {
        actions = {
            a(f(i = x, j = y));
        }
        default_action = a(f(j = x, i = y), 0);
    }
    apply {
        t.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);
top(c()) main;
