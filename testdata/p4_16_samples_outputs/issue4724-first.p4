#include <core.p4>

enum bit<2> e {
    e0 = 2w0,
    e1 = 2w1,
    e2 = 2w2,
    e3 = 2w3
}

const bit<2> c = e.e0;
extern void foo(inout bit<2> a);
control ingress() {
    apply {
        bit<2> x = 2w2;
        foo(x);
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
