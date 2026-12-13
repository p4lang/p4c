#include <core.p4>

struct eth_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

control ingress() {
    @name("ingress.key_0") bit<32> key_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
    }
    @name("ingress.a") action a() {
    }
    @name("ingress.a") action a_1() {
    }
    @name("ingress.a") action a_2() {
    }
    @name("ingress.tb1") table tb1_0 {
        actions = {
            a();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @name("ingress.tb2") table tb2_0 {
        actions = {
            a_1();
            @defaultonly NoAction_2();
        }
        default_action = NoAction_2();
    }
    @name("ingress.tb") table tb_0 {
        key = {
            key_0: exact @name("abc");
        }
        actions = {
            a_2();
            @defaultonly NoAction_3();
        }
        default_action = NoAction_3();
    }
    @hidden action issue4596l31() {
        key_0 = 32w0;
    }
    @hidden table tbl_issue4596l31 {
        actions = {
            issue4596l31();
        }
        const default_action = issue4596l31();
    }
    apply {
        tb1_0.apply();
        tb2_0.apply();
        tbl_issue4596l31.apply();
        tb_0.apply();
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
