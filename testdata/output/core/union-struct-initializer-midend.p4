header H {
    bit<8> x;
}

struct S {
    bit<8> n;
    H      u_a;
    H      u_b;
}

extern bit<8> get(in S s);
control C(out bit<8> y) {
    H s_0_u_a;
    H s_0_u_b;
    @hidden action unionstructinitializer22() {
        s_0_u_a.setInvalid();
        s_0_u_b.setInvalid();
        s_0_u_a.setValid();
        s_0_u_b.setInvalid();
        s_0_u_a.setValid();
        s_0_u_a.x = 8w1;
        s_0_u_b.setInvalid();
        y = get((S){n = 8w3,u_a = s_0_u_a,u_b = s_0_u_b});
    }
    @hidden table tbl_unionstructinitializer22 {
        actions = {
            unionstructinitializer22();
        }
        const default_action = unionstructinitializer22();
    }
    apply {
        tbl_unionstructinitializer22.apply();
    }
}

control I(out bit<8> y);
package Top(I c);
Top(C()) main;
