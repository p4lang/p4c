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
    G_bit8 v = (G_bit8){f = 8w1};
    action a(in bool e, in G_bit8 s) {
        sink<bool>(e);
        sink<G_bit8>(s);
    }
    action c(in T e) {
        sink<T>(e);
    }
    table t {
        actions = {
            a((bool)b, v);
        }
        default_action = a((bool)b, v);
    }
    table u {
        key = {
            k: exact @name("k");
        }
        actions = {
            c((T)8w0);
            @defaultonly NoAction();
        }
        const entries = {
                        8w1 : c((T)8w0);
        }
        default_action = NoAction();
    }
    apply {
        t.apply();
        u.apply();
    }
}

control CT(in bit<1> b, in bit<8> k);
package P(CT c);
P(C()) main;
