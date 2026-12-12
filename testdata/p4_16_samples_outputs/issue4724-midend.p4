#include <core.p4>

extern void foo(inout bit<2> a);
control ingress() {
    @name("ingress.x") bit<2> x_0;
    @hidden action issue4724l20() {
        x_0 = 2w2;
        foo(x_0);
    }
    @hidden table tbl_issue4724l20 {
        actions = {
            issue4724l20();
        }
        const default_action = issue4724l20();
    }
    apply {
        tbl_issue4724l20.apply();
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
