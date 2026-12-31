#include <core.p4>

typedef error Err_t;
struct S {
    Err_t  e;
    bit<8> b;
}

const error E1 = error.NoMatch;
const Err_t E2 = Err_t.StackOutOfBounds;
const S S1 = (S){e = error.PacketTooShort,b = 8w1};
control C(inout bit<8> x, out error e) {
    apply {
        const error local = error.HeaderTooShort;
        x = 8w1;
        e = (x == 8w1 ? Err_t.StackOutOfBounds : error.HeaderTooShort);
    }
}

control Ctrl(inout bit<8> x, out error e);
package Top(Ctrl c);
Top(C()) main;
