#include <core.p4>

header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H      h;
    bit<8> c;
}

const H h = (H){a = 8w1,b = 8w2};
const S s = (S){h = (H){a = 8w3,b = 8w4},c = 8w5};
control C(inout bit<8> x, inout bool b, in H[2] st) {
    action a() {
    }
    table t {
        key = {
            true: exact @name("valid");
        }
        actions = {
            a();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        t.apply();
        b = b;
        ((H){a = 8w1,b = 8w2}).isValid();
        b = b || st == (H[2]){(H){a = 8w6,b = 8w7},(H){a = 8w8,b = 8w9}};
        x = 8w5;
    }
}

control CT(inout bit<8> x, inout bool b, in H[2] st);
package Top(CT c);
Top(C()) main;
