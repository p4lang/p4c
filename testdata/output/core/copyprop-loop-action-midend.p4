control c(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r) {
    @name("c.j") bit<16> j_0;
    @name("c.add_v") action add_v() {
        r = r + v;
        v = 16w0;
    }
    @name("c.add_j") action add_j() {
        r = r + j_0;
    }
    @name("c.add_w") action add_w() {
        r = r + w;
        w = 16w0;
    }
    @name("c.add_k") action add_k() {
        r = r + 16w4;
    }
    @hidden action copyproploopaction30() {
        j_0 = 16w1;
    }
    @hidden action copyproploopaction30_0() {
        j_0 = 16w2;
    }
    @hidden action copyproploopaction30_1() {
        j_0 = 16w3;
    }
    @hidden action copyproploopaction26() {
        v = 16w4;
        w = 16w4;
        k = 16w4;
        j_0 = 16w0;
    }
    @hidden table tbl_copyproploopaction26 {
        actions = {
            copyproploopaction26();
        }
        const default_action = copyproploopaction26();
    }
    @hidden table tbl_add_v {
        actions = {
            add_v();
        }
        const default_action = add_v();
    }
    @hidden table tbl_add_j {
        actions = {
            add_j();
        }
        const default_action = add_j();
    }
    @hidden table tbl_add_k {
        actions = {
            add_k();
        }
        const default_action = add_k();
    }
    @hidden table tbl_copyproploopaction30 {
        actions = {
            copyproploopaction30();
        }
        const default_action = copyproploopaction30();
    }
    @hidden table tbl_add_v_0 {
        actions = {
            add_v();
        }
        const default_action = add_v();
    }
    @hidden table tbl_add_j_0 {
        actions = {
            add_j();
        }
        const default_action = add_j();
    }
    @hidden table tbl_add_k_0 {
        actions = {
            add_k();
        }
        const default_action = add_k();
    }
    @hidden table tbl_copyproploopaction30_0 {
        actions = {
            copyproploopaction30_0();
        }
        const default_action = copyproploopaction30_0();
    }
    @hidden table tbl_add_v_1 {
        actions = {
            add_v();
        }
        const default_action = add_v();
    }
    @hidden table tbl_add_j_1 {
        actions = {
            add_j();
        }
        const default_action = add_j();
    }
    @hidden table tbl_add_k_1 {
        actions = {
            add_k();
        }
        const default_action = add_k();
    }
    @hidden table tbl_copyproploopaction30_1 {
        actions = {
            copyproploopaction30_1();
        }
        const default_action = copyproploopaction30_1();
    }
    @hidden table tbl_add_w {
        actions = {
            add_w();
        }
        const default_action = add_w();
    }
    @hidden table tbl_add_w_0 {
        actions = {
            add_w();
        }
        const default_action = add_w();
    }
    @hidden table tbl_add_w_1 {
        actions = {
            add_w();
        }
        const default_action = add_w();
    }
    apply {
        tbl_copyproploopaction26.apply();
        tbl_add_v.apply();
        tbl_add_j.apply();
        tbl_add_k.apply();
        tbl_copyproploopaction30.apply();
        tbl_add_v_0.apply();
        tbl_add_j_0.apply();
        tbl_add_k_0.apply();
        tbl_copyproploopaction30_0.apply();
        tbl_add_v_1.apply();
        tbl_add_j_1.apply();
        tbl_add_k_1.apply();
        tbl_copyproploopaction30_1.apply();
        tbl_add_w.apply();
        tbl_add_w_0.apply();
        tbl_add_w_1.apply();
    }
}

control C(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r);
package top(C _c);
top(c()) main;
