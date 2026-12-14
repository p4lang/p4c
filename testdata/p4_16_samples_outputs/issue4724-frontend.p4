#include <core.p4>

extern void foo(inout bit<2> a);
control ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut) {
    @name("ingress.noOverflow") bit<2> noOverflow_0;
    @name("ingress.overflow") bit<2> overflow_0;
    apply {
        noOverflow_0 = 2w2;
        overflow_0 = 2w0;
        foo(noOverflow_0);
        noOverflowOut = noOverflow_0;
        overflowOut = overflow_0;
    }
}

control Ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut);
package top(Ingress ig);
top(ingress()) main;
