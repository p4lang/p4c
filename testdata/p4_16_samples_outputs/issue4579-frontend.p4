#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    @name("retval") bit<8> retval;
    retval = x;
    return retval;
}
control c() {
    @name("c.x") bit<8> x_0;
    apply {
        x_0 = 8w1;
        switch (f(x_0)) {
            8w0: {
            }
            default: {
            }
        }
    }
}

control C();
package top(C c);
top(c()) main;
