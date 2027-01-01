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
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("C.a") action a_1() {
    }
    @name("C.t") table t_0 {
        key = {
            true: exact @name("valid");
        }
        actions = {
            a_1();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    apply {
        t_0.apply();
        b = b;
        b = b || st == (H[2]){(H){a = 8w6,b = 8w7},(H){a = 8w8,b = 8w9}};
        x = 8w5;
    }
}

control CT(inout bit<8> x, inout bool b, in H[2] st);
package Top(CT c);
Top(C()) main;
