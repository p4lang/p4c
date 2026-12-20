#include <core.p4>

enum bit<4> E {
    A = 4w2,
    B = 4w3
}

const bit<4> x = E.A;
const bit<4> z = E.B;
const bool different = true;
const bool mixed = true;
const bit<4> shifted = 4w4;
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
