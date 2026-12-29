#include <core.p4>

void __() {
}
struct S<T> {
    T val;
}

struct S_bit8 {
    bit<8> val;
}

extern Helper {
    Helper();
    abstract bit<8> compute(in bit<8> v);
}

control C(inout bit<8> out8) {
    @name("C.tmp_32") bit<8> tmp_22;
    @name(".top_act") action top_act_0() {
        out8 = out8 + 8w1;
    }
    @name("C.h") Helper() h_0 = {
        bit<8> compute(in bit<8> v) {
            return v;
        }
    };
    @name("C.local_act") action local_act() {
        out8 = out8 + 8w1;
    }
    @hidden action issue60661l61() {
        out8 = out8 + 8w1;
        out8 = out8 + 8w2;
        out8 = out8 + 8w3;
    }
    @hidden action issue60661l66() {
        tmp_22 = h_0.compute(8w4);
        out8 = out8 + tmp_22;
    }
    @hidden table tbl_issue60661l61 {
        actions = {
            issue60661l61();
        }
        const default_action = issue60661l61();
    }
    @hidden table tbl_top_act {
        actions = {
            top_act_0();
        }
        const default_action = top_act_0();
    }
    @hidden table tbl_local_act {
        actions = {
            local_act();
        }
        const default_action = local_act();
    }
    @hidden table tbl_issue60661l66 {
        actions = {
            issue60661l66();
        }
        const default_action = issue60661l66();
    }
    apply {
        tbl_issue60661l61.apply();
        tbl_top_act.apply();
        tbl_local_act.apply();
        tbl_issue60661l66.apply();
    }
}

control Proto(inout bit<8> out8);
package Top(Proto p);
Top(C()) main;
