#include <core.p4>

extern void foo(inout bit<2> a);
control ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut) {
    @name("ingress.noOverflow") bit<2> noOverflow_0;
    @hidden action issue4724l21() {
        noOverflow_0 = 2w2;
        foo(noOverflow_0);
        noOverflowOut = noOverflow_0;
        overflowOut = 2w0;
    }
    @hidden table tbl_issue4724l21 {
        actions = {
            issue4724l21();
        }
        const default_action = issue4724l21();
    }
    apply {
        tbl_issue4724l21.apply();
    }
}

control Ingress(inout bit<2> noOverflowOut, inout bit<2> overflowOut);
package top(Ingress ig);
top(ingress()) main;
