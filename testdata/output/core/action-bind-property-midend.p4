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

control c(inout bit<8> x, inout bit<8> y) {
    @name("c.key_0") bit<8> key_0;
    @name("c.b") bit<8> b_1;
    @name("c.b") bit<8> b_2;
    @name("c.b") bit<8> b_9;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_4() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_5() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_6() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_7() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_8() {
    }
    @name("c.value") action value_1(@name("d") bit<8> d) {
        x = d + 8w16;
    }
    @name("c.value") action value_2(@name("d") bit<8> d_2) {
        b_1 = f(y);
        x = b_1 + d_2;
    }
    @name("c.value") action value_3(@name("d") bit<8> d_3) {
        b_2 = g(y);
        x = b_2 + d_3;
    }
    @name("c.value") action value_4(@name("d") bit<8> d_4) {
        b_9 = .value(y);
        x = b_9 + d_4;
    }
    @name("c.value") action value_5(@name("d") bit<8> d_5) {
        x = (bit<8>)y[3:0] + d_5;
    }
    @name("c.array") action array() {
        x = 8w1;
    }
    @name("c.result") action result() {
    }
    @name("c.pair") action pair(@name("d") bit<8> d_6) {
        x = y + 8w2 + d_6;
    }
    @name("c.t1") table t1_0 {
        my_action = value_1(8w3);
        actions = {
            value_1();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @name("c.t2") table t2_0 {
        actions = {
            array();
            @defaultonly NoAction_2();
        }
        my_action = array();
        default_action = NoAction_2();
    }
    @name("c.t3") table t3_0 {
        actions = {
            result();
            @defaultonly NoAction_3();
        }
        my_action = result();
        default_action = NoAction_3();
    }
    @name("c.t4") table t4_0 {
        actions = {
            value_2();
            @defaultonly NoAction_4();
        }
        my_action = value_2(8w3);
        default_action = NoAction_4();
    }
    @name("c.t5") table t5_0 {
        actions = {
            value_3();
            @defaultonly NoAction_5();
        }
        my_actions = { value_3(8w3), value_3(8w4) };
        default_action = NoAction_5();
    }
    @name("c.t6") table t6_0 {
        key = {
            key_0: exact @name("k");
        }
        actions = {
            value_4();
            @defaultonly NoAction_6();
        }
        my_action = value_4(8w3);
        default_action = NoAction_6();
    }
    @name("c.t7") table t7_0 {
        actions = {
            pair();
            @defaultonly NoAction_7();
        }
        my_action = pair(8w3);
        default_action = NoAction_7();
    }
    @name("c.t8") table t8_0 {
        actions = {
            value_5();
            @defaultonly NoAction_8();
        }
        my_action = value_5(8w3);
        default_action = NoAction_8();
    }
    @hidden action actionbindproperty60() {
        key_0 = .value(y);
    }
    @hidden table tbl_actionbindproperty60 {
        actions = {
            actionbindproperty60();
        }
        const default_action = actionbindproperty60();
    }
    apply {
        t1_0.apply();
        t2_0.apply();
        t3_0.apply();
        t4_0.apply();
        t5_0.apply();
        tbl_actionbindproperty60.apply();
        t6_0.apply();
        t7_0.apply();
        t8_0.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);
top(c()) main;
