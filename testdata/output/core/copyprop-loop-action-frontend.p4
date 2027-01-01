control c(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r) {
    @name("c.j") bit<16> j_0;
    @name("c.i") bit<8> i_0;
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
        r = r + k;
    }
    apply {
        v = 16w4;
        w = 16w4;
        k = 16w4;
        j_0 = 16w0;
        for (; j_0 < 16w3; j_0 = j_0 + 16w1) {
            add_v();
            add_j();
            add_k();
        }
        for (@name("c.i") bit<8> i_0 in 8w0 .. 8w2) {
            add_w();
        }
    }
}

control C(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r);
package top(C _c);
top(c()) main;
