#include <core.p4>

typedef error Err_t;
struct S {
    Err_t  e;
    bit<8> b;
}

control C(inout bit<8> x, out error e) {
    @name("C.tmp") error tmp;
    apply {
        x = 8w1;
        if (x == 8w1) {
            tmp = Err_t.StackOutOfBounds;
        } else {
            tmp = error.HeaderTooShort;
        }
        e = tmp;
    }
}

control Ctrl(inout bit<8> x, out error e);
package Top(Ctrl c);
Top(C()) main;
