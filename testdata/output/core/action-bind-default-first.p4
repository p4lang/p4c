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
        key = {
            y: exact @name("y");
        }
        actions = {
            value(f(y));
        }
        default_action = value(.f(y), 8w3);
        const entries = {
                        8w1 : value(f(y), 8w4);
        }
    }
    table array_argument {
        actions = {
            array((bit<8>[2]){8w1,8w2});
        }
        default_action = array((bit<8>[2]){8w1,8w2});
    }
    table default_fields {
        actions = {
            pair((S){f = y,g = 8w0});
        }
        default_action = pair((S){f = y,g = 8w0});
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
