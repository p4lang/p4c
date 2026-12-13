#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    return x;
}
control c() {
    apply {
        bit<8> x = 1;
        switch (f(x)) {
            0: {
            }
            default: {
            }
        }
    }
}

control C();
package top(C c);
top(c()) main;
