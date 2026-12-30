control c(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r) {
    bit<16> j;
    action add_v() {
        r = r + v;
        v = 16w0;
    }
    action add_j() {
        r = r + j;
    }
    action add_w() {
        r = r + w;
        w = 16w0;
    }
    action add_k() {
        r = r + k;
    }
    apply {
        v = 16w4;
        w = 16w4;
        k = 16w4;
        j = 16w0;
        for (; j < 16w3; j = j + 16w1) {
            add_v();
            add_j();
            add_k();
        }
        for (bit<8> i in 8w0 .. 8w2) {
            add_w();
        }
    }
}

control C(inout bit<16> v, inout bit<16> w, inout bit<16> k, inout bit<16> r);
package top(C _c);
top(c()) main;
