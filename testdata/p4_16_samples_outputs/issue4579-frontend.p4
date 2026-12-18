#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    @name("retval") bit<8> retval;
    retval = x;
    return retval;
}
control c(inout bit<8> y) {
    @name("c.x") bit<8> x_2;
    @name("c.x_0") bit<8> x_3;
    @name("c.retval") bit<8> retval_1;
    @name("c.inlinedRetval") bit<8> inlinedRetval_0;
    apply {
        x_2 = 8w1;
        switch (f(x_2)) {
            8w0: {
                y = 8w0;
            }
            default: {
                x_3 = x_2;
                retval_1 = x_3;
                inlinedRetval_0 = retval_1;
                y = inlinedRetval_0;
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
