extern void get(out bit<16> x);
control c(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n) {
    @name("c.i") bit<8> i_0;
    apply {
        a = 16w100;
        b = 16w200;
        s[0] = 16w300;
        for (i_0 = 8w0; i_0 < 8w2; i_0 = i_0 + 8w1) {
            a[7:0] = a[7:0] + 8w254;
            s[n] = s[0] - b;
            get(b);
        }
    }
}

control C(inout bit<16> a, inout bit<16> b, inout bit<16>[2] s, in bit<8> n);
package top(C _c);
top(c()) main;
