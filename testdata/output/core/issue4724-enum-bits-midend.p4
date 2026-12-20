#include <core.p4>

control C(inout bool a, inout bit<4> b, inout bool c) {
    @hidden action issue4724enumbits16() {
        a = true;
        b = 4w4;
        c = true;
    }
    @hidden table tbl_issue4724enumbits16 {
        actions = {
            issue4724enumbits16();
        }
        const default_action = issue4724enumbits16();
    }
    apply {
        tbl_issue4724enumbits16.apply();
    }
}

control I(inout bool a, inout bit<4> b, inout bool c);
package P(I c);
P(C()) main;
