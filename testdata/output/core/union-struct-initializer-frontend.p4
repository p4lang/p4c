header H {
    bit<8> x;
}

header_union U {
    H a;
    H b;
}

struct Input {
    U choice;
}

struct S {
    bit<8> n;
    U      u;
}

extern bit<8> get(in S s);
control C(in U[2] st, in Input src, out bit<8> fromLocal, out bit<8> fromStack, out bit<8> fromMember, out bit<8> fromNested) {
    @name("C.s") S s_0;
    apply {
        s_0.u.a.setInvalid();
        s_0.u.b.setInvalid();
        s_0.n = 8w3;
        s_0.u.a.setValid();
        s_0.u.a = (H){x = 8w1};
        fromLocal = get(s_0);
        fromStack = get((S){n = 8w1,u = st[0]});
        fromMember = get((S){u = src.choice,n = 8w2});
        fromNested = get((S){n = 8w4,u = ((S){n = 8w5,u = st[1]}).u});
    }
}

control I(in U[2] st, in Input src, out bit<8> fromLocal, out bit<8> fromStack, out bit<8> fromMember, out bit<8> fromNested);
package Top(I c);
Top(C()) main;
