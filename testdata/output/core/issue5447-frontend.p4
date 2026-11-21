#include <core.p4>

type bit<8> T;
extern void sink(in bit<8> x);
control C() {
    @name("C.e") T e_0;
    @name("C.a") action a() {
        e_0 = (T)8w0;
        sink((bit<8>)e_0);
    }
    @name("C.t") table t_0 {
        actions = {
            a();
        }
        const default_action = a();
    }
    apply {
        t_0.apply();
    }
}

control CT();
package P(CT c);
P(C()) main;
