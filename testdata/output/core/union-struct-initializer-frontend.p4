header H {
    bit<8> x;
}

header_union U {
    H a;
    H b;
}

struct S {
    bit<8> n;
    U      u;
}

extern bit<8> get(in S s);
control C(out bit<8> y) {
    @name("C.s") S s_0;
    apply {
        s_0.u.a.setInvalid();
        s_0.u.b.setInvalid();
        s_0.n = 8w3;
        s_0.u.a.setValid();
        s_0.u.a = (H){x = 8w1};
        y = get(s_0);
    }
}

control I(out bit<8> y);
package Top(I c);
Top(C()) main;
