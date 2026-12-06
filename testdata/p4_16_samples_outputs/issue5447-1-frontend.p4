#include <core.p4>

type bit<8> T;
struct G<X> {
    X f;
}

struct G_bit8 {
    bit<8> f;
}

extern void sink<X>(in X x);
control C(in bit<1> b, in bit<8> k) {
    @name("C.v") G_bit8 v_0;
    @name("C.e") bool e_0;
    @name("C.s") G_bit8 s_0;
    @name("C.e") T e_1;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("C.a") action a() {
        e_0 = (bool)b;
        s_0 = v_0;
        sink<bool>(e_0);
        sink<G_bit8>(s_0);
    }
    @name("C.c") action c_1() {
        e_1 = (T)8w0;
        sink<T>(e_1);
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
    apply {
        v_0 = (G_bit8){f = 8w1};
        t_0.apply();
        u_0.apply();
    }
}

control CT(in bit<1> b, in bit<8> k);
package P(CT c);
P(C()) main;
