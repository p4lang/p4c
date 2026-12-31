#include <core.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H      h;
    bit<8> c;
}

control C(inout bit<8> x, inout bool b, in H[2] st) {
    bool key_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("C.a") action a_1() {
    }
    @name("C.t") table t_0 {
        key = {
            key_0: exact @name("valid");
        }
        actions = {
            a_1();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @hidden action constheadervalid27() {
        key_0 = true;
    }
    @hidden action constheadervalid40() {
        b = b || st[0].isValid() && st[0].a == 8w6 && st[0].b == 8w7 && (st[1].isValid() && st[1].a == 8w8 && st[1].b == 8w9);
        x = 8w5;
    }
    @hidden table tbl_constheadervalid27 {
        actions = {
            constheadervalid27();
        }
        const default_action = constheadervalid27();
    }
    @hidden table tbl_constheadervalid40 {
        actions = {
            constheadervalid40();
        }
        const default_action = constheadervalid40();
    }
    apply {
        tbl_constheadervalid27.apply();
        t_0.apply();
        tbl_constheadervalid40.apply();
    }
}

control CT(inout bit<8> x, inout bool b, in H[2] st);
package Top(CT c);
Top(C()) main;
