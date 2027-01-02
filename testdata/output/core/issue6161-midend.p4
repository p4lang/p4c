#include <core.p4>

header H {
    bit<8> x;
}

struct S {
    H      h;
    bit<8> b;
}

extern Virtual {
    Virtual();
    abstract bit<8> f(in bit<8> v);
    bit<8> run(in bit<8> v);
}

control C(inout bit<8> y) {
    @name("C.impl") Virtual() impl_0 = {
        bit<8> f(in bit<8> v) {
            H s_0_h;
            s_0_h.setValid();
            s_0_h.x = v;
            return v + 8w1;
        }
    };
    @hidden action issue6161l36() {
        y = impl_0.run(y);
    }
    @hidden table tbl_issue6161l36 {
        actions = {
            issue6161l36();
        }
        const default_action = issue6161l36();
    }
    apply {
        tbl_issue6161l36.apply();
    }
}

control CT(inout bit<8> y);
package Top(CT c);
Top(C()) main;
