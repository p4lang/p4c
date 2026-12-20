#include <core.p4>

control c(inout bit<8> y) {
    @name("c.x") bit<8> x;
    @name("c.x_0") bit<8> x_3;
    @name("c.retval") bit<8> retval;
    @name("c.inlinedRetval") bit<8> inlinedRetval_1;
    @name("c.x_2") bit<8> x_4;
    @name("c.retval") bit<8> retval_1;
    @name("c.inlinedRetval_0") bit<8> inlinedRetval_2;
    apply {
        x = 8w1;
        x_3 = x;
        retval = x_3;
        inlinedRetval_1 = retval;
        switch (inlinedRetval_1) {
            8w0: {
                y = 8w0;
            }
            default: {
                x_4 = x;
                retval_1 = x_4;
                inlinedRetval_2 = retval_1;
                y = inlinedRetval_2;
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
