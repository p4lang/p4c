#include <core.p4>

extern void sink(in bit<8> x);
control C() {
    @name("C.a") action a() {
        sink(8w0);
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
