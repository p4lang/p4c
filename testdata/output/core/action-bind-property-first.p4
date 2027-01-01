#include <core.p4>

extern bit<8> f(in bit<8> i);
extern bit<8> f(in bit<8> i, in bit<8> j);
extern bit<8> g(in bit<8> i, in bit<8> j=1);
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
        my_action = value(8w0x10, 8w3);
        actions = {
            value(8w16);
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table t2 {
        actions = {
            array((bit<8>[2]){8w1,8w2});
            @defaultonly NoAction();
        }
        my_action = array((bit<8>[2]){8w1,8w2});
        default_action = NoAction();
    }
    table t3 {
        actions = {
            result(_);
            @defaultonly NoAction();
        }
        my_action = result(_);
        default_action = NoAction();
    }
    table t4 {
        actions = {
            value(f(y));
            @defaultonly NoAction();
        }
        my_action = value(f(y), 8w3);
        default_action = NoAction();
    }
    table t5 {
        actions = {
            value(g(y));
            @defaultonly NoAction();
        }
        my_actions = { value(g(i = y, j = 8w1), 8w3), value(g(i = y, j = 8w1), 8w4) };
        default_action = NoAction();
    }
    table t6 {
        key = {
            .value(y): exact @name("k");
        }
        actions = {
            value(.value(y));
            @defaultonly NoAction();
        }
        my_action = value(.value(y), 8w3);
        default_action = NoAction();
    }
    table t7 {
        actions = {
            pair((S){f = y,g = 8w2});
            @defaultonly NoAction();
        }
        my_action = pair((S){g = 8w2,f = y}, 8w3);
        default_action = NoAction();
    }
    table t8 {
        actions = {
            value((byte_t)y[3:0]);
            @defaultonly NoAction();
        }
        my_action = value((bit<8>)y[3:0], 8w3);
        default_action = NoAction();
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
