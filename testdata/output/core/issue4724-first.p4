#include <core.p4>

enum bit<2> e {
    e0 = 2w0,
    e1 = 2w1,
    e2 = 2w2,
    e3 = 2w3
}

const bit<2> c = e.e0;
const bit<2> d = e.e2;
extern void foo(inout bit<2> a);
control ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut) {
    apply {
        bit<2> noOverflow = 2w2;
        bit<2> overflow = 2w0;
        foo(noOverflow);
        noOverflowOut = noOverflow;
        overflowOut = overflow;
    }
}

control Ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut);
package top(Ingress ig);
top(ingress()) main;
