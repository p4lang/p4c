enum bit<8> E {
    A = 8w1,
    B = 8w1,
    C = 8w2
}

enum int<8> F {
    X = -8s1,
    Y = -8s1,
    Z = 8s2
}

struct S {
    E f;
}

struct T {
    F g;
}

const S a = (S){f = E.A};
const S b = (S){f = E.B};
const S c3 = (S){f = E.C};
const T x = (T){g = F.X};
const T y = (T){g = F.Y};
control c(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq);
package top(c _c);
control test(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq) {
    apply {
        eq = true;
        ne = false;
        neq = true;
        seq = true;
        ieq = true;
    }
}

top(test()) main;
