#include <core.p4>

control C(inout bool a, inout bit<4> b, inout bool c) {
    apply {
        a = true;
        b = 4w4;
        c = true;
    }
}

control I(inout bool a, inout bit<4> b, inout bool c);
package P(I c);
P(C()) main;
