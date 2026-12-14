#include <core.p4>

struct G<X> {
    X f;
}

struct G_bit8 {
    bit<8> f;
}

extern void sink<X>(in X x);
control C(in bit<1> b, in bit<8> k) {
    @name("C.v") G_bit8 v_0;
    @name("C.s") G_bit8 s_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("C.a") action a() {
        s_0.f = v_0.f;
        sink<bool>((bool)b);
        sink<G_bit8>(s_0);
    }
    @name("C.c") action c_1() {
        sink<bit<8>>(8w0);
    }
    @name("C.t") table t_0 {
        actions = {
            a();
        }
        default_action = a();
    }
    @name("C.u") table u_0 {
        key = {
            k: exact @name("k");
        }
        actions = {
            c_1();
            @defaultonly NoAction_1();
        }
        const entries = {
                        8w1 : c_1();
        }
        default_action = NoAction_1();
    }
    @hidden action issue54471l18() {
        v_0.f = 8w1;
    }
    @hidden table tbl_issue54471l18 {
        actions = {
            issue54471l18();
        }
        const default_action = issue54471l18();
    }
    apply {
        tbl_issue54471l18.apply();
        t_0.apply();
        u_0.apply();
    }
}

control CT(in bit<1> b, in bit<8> k);
package P(CT c);
P(C()) main;
