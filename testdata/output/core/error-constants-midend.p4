#include <core.p4>

struct S {
    error  e;
    bit<8> b;
}

control C(inout bit<8> x, out error e) {
    @hidden action errorconstants22() {
        x = 8w1;
        e = error.StackOutOfBounds;
    }
    @hidden table tbl_errorconstants22 {
        actions = {
            errorconstants22();
        }
        const default_action = errorconstants22();
    }
    apply {
        tbl_errorconstants22.apply();
    }
}

control Ctrl(inout bit<8> x, out error e);
package Top(Ctrl c);
Top(C()) main;
