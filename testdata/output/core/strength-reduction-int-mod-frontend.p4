#include <core.p4>

control C(inout bit<8> x);
package P(C c);
control CImpl_0(inout bit<8> x) {
    @name("CImpl_0.tmp") bool tmp;
    @name("CImpl_0.retval") bool retval;
    @name("CImpl_0.inlinedRetval") bool inlinedRetval_0;
    apply {
        x = 8w1;
        retval = true;
        inlinedRetval_0 = retval;
        tmp = inlinedRetval_0;
        if (tmp) {
            x = x + 8w1;
        }
        x = x + 8w0;
    }
}

P(CImpl_0()) main;
