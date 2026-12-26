header H {
    bit<8> x;
}

header_union U {
    H a;
    H b;
}

struct Input {
    H choice_a;
    H choice_b;
}

struct S {
    bit<8> n;
    H      u_a;
    H      u_b;
}

extern bit<8> get(in S s);
control C(in U[2] st, in Input src, out bit<8> fromLocal, out bit<8> fromStack, out bit<8> fromMember, out bit<8> fromNested) {
    H s_0_u_a;
    H s_0_u_b;
    @hidden action unionstructinitializer28() {
        s_0_u_a.setInvalid();
        s_0_u_b.setInvalid();
        s_0_u_a.setValid();
        s_0_u_b.setInvalid();
        s_0_u_a.setValid();
        s_0_u_a.x = 8w1;
        s_0_u_b.setInvalid();
        fromLocal = get((S){n = 8w3,u_a = s_0_u_a,u_b = s_0_u_b});
        fromStack = get((S){n = 8w1,u_a = st[0].a,u_b = st[0].b});
        fromMember = get((S){u_a = src.choice_a,u_b = src.choice_b,n = 8w2});
        fromNested = get((S){n = 8w4,u_a = ((S){n = 8w5,u_a = st[1].a,u_b = st[1].b}).u_a,u_b = ((S){n = 8w5,u_a = st[1].a,u_b = st[1].b}).u_b});
    }
    @hidden table tbl_unionstructinitializer28 {
        actions = {
            unionstructinitializer28();
        }
        const default_action = unionstructinitializer28();
    }
    apply {
        tbl_unionstructinitializer28.apply();
    }
}

control I(in U[2] st, in Input src, out bit<8> fromLocal, out bit<8> fromStack, out bit<8> fromMember, out bit<8> fromNested);
package Top(I c);
Top(C()) main;
