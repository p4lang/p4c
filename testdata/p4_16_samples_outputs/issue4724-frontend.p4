#include <core.p4>

extern void foo(inout bit<2> a);
control ingress() {
    @name("ingress.x") bit<2> x_0;
    apply {
        x_0 = 2w2;
        foo(x_0);
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
