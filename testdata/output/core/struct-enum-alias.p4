enum bit<8> E {
    A = 1,
    B = 1,
    C = 2
}

enum int<8> F {
    X = -1,
    Y = -1,
    Z = 2
}

struct S {
    E f;
}

struct T {
    F g;
}

const S a = {f = E.A};
const S b = {f = E.B};
const S c3 = {f = E.C};
const T x = {g = F.X};
const T y = {g = F.Y};
control c(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq);
package top(c _c);
control test(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq) {
    apply {
        eq = a == b;
        ne = a != b;
        neq = a != c3;
        seq = E.A == E.B;
        ieq = x == y;
    }
}

top(test()) main;
