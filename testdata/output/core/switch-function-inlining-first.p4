#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    return x;
}
control c(inout bit<8> y) {
    apply {
        bit<8> x = 8w1;
        switch (f(x)) {
            8w0: {
                y = 8w0;
            }
            default: {
                y = f(x);
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
