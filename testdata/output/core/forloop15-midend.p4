extern void get(out bit<16> x);
control c(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n) {
    @hidden action forloop15l18() {
        s[8w0] = 16w100;
    }
    @hidden action forloop15l18_0() {
        s[8w1] = 16w100;
    }
    @hidden action forloop15l13() {
        a = 16w100;
        b = 16w200;
        s[0] = 16w300;
        a[7:0] = 8w98;
    }
    @hidden action forloop15l18_1() {
        s[8w0] = s[0] - b;
    }
    @hidden action forloop15l18_2() {
        s[8w1] = s[0] - b;
    }
    @hidden action forloop15l17() {
        get(b);
        a[7:0] = a[7:0] + 8w254;
    }
    @hidden action forloop15l19() {
        get(b);
    }
    @hidden table tbl_forloop15l13 {
        actions = {
            forloop15l13();
        }
        const default_action = forloop15l13();
    }
    @hidden table tbl_forloop15l18 {
        actions = {
            forloop15l18();
        }
        const default_action = forloop15l18();
    }
    @hidden table tbl_forloop15l18_0 {
        actions = {
            forloop15l18_0();
        }
        const default_action = forloop15l18_0();
    }
    @hidden table tbl_forloop15l17 {
        actions = {
            forloop15l17();
        }
        const default_action = forloop15l17();
    }
    @hidden table tbl_forloop15l18_1 {
        actions = {
            forloop15l18_1();
        }
        const default_action = forloop15l18_1();
    }
    @hidden table tbl_forloop15l18_2 {
        actions = {
            forloop15l18_2();
        }
        const default_action = forloop15l18_2();
    }
    @hidden table tbl_forloop15l19 {
        actions = {
            forloop15l19();
        }
        const default_action = forloop15l19();
    }
    apply {
        tbl_forloop15l13.apply();
        if (n == 8w0) {
            tbl_forloop15l18.apply();
        } else if (n == 8w1) {
            tbl_forloop15l18_0.apply();
        }
        tbl_forloop15l17.apply();
        if (n == 8w0) {
            tbl_forloop15l18_1.apply();
        } else if (n == 8w1) {
            tbl_forloop15l18_2.apply();
        }
        tbl_forloop15l19.apply();
    }
}

control C(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n);
package top(C _c);
top(c()) main;
