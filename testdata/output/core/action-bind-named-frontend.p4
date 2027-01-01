#include <core.p4>

@pure extern bit<8> f(in bit<8> v);
control c(inout bit<8> x, inout bit<8> y) {
    @name("c.b") bit<8> b_0;
    @name("c.b") bit<8> b_1;
    @name("c.b") bit<8> b_7;
    @name("c.b") bit<8> b_8;
    @name("c.i") bit<8> i_0;
    @name("c.b") bit<8> b_9;
    @name("c.i") bit<8> i_3;
    @name("c.b") bit<8> b_10;
    @name("c.i") bit<8> i_4;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("c.a") action a(@name("d") bit<8> d) {
        b_0 = 8w1;
        x = x + b_0 + d;
    }
    @name("c.a") action a_1(@name("d") bit<8> d_2) {
        b_1 = 8w1;
        x = x + b_1 + d_2;
    }
    @name("c.a") action a_2(@name("d") bit<8> d_3) {
        b_7 = 8w1;
        x = x + b_7 + d_3;
    }
    @name("c.a2") action a2(@name("d") bit<8> d_4, @name("e") bit<8> e) {
        b_8 = 8w1;
        i_0 = y;
        x = x + b_8 + d_4;
        i_0 = i_0 + e;
        y = i_0;
    }
    @name("c.a2") action a2_1(@name("d") bit<8> d_5, @name("e") bit<8> e_1) {
        b_9 = 8w1;
        i_3 = y;
        x = x + b_9 + d_5;
        i_3 = i_3 + e_1;
        y = i_3;
    }
    @name("c.a2") action a2_2(@name("d") bit<8> d_6, @name("e") bit<8> e_2) {
        b_10 = 8w1;
        i_4 = y;
        x = x + b_10 + d_6;
        i_4 = i_4 + e_2;
        y = i_4;
    }
    @name("c.t1") table t1_0 {
        actions = {
            a();
        }
        default_action = a(d = 8w3);
    }
    @name("c.t2") table t2_0 {
        key = {
            x: exact @name("x");
        }
        actions = {
            a_1();
            a2();
        }
        const entries = {
                        8w1 : a_1(d_2 = 8w3);
                        8w2 : a2(d_4 = 8w4, e = 8w5);
        }
        default_action = a2(d_4 = 8w4, e = 8w5);
    }
    @name("c.t3") table t3_0 {
        actions = {
            a2_1();
        }
        default_action = a2_1(f(8w4), 8w5);
    }
    @name("c.t4") table t4_0 {
        my_action = a_2(d_3 = 8w3);
        my_actions = { a_2(d_3 = 8w3), a2_2(d_6 = 8w4, e_2 = 8w5) };
        actions = {
            a_2();
            a2_2();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    apply {
        t1_0.apply();
        t2_0.apply();
        t3_0.apply();
        t4_0.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);
top(c()) main;
