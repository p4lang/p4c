header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H      h;
    bit<8> c;
}

struct G<T> {
    T t;
}

struct G_bit8 {
    bit<8> t;
}

control Inner(inout bit<8> x)(H h, H[2] st, S s, G_bit8 g) {
    apply {
        x = x + h.a + st[1].b;
        x = x - st[x].a + s.h.b + s.c + g.t;
        H[2] copy;
        copy = st;
        x = x + copy[0].a;
    }
}

control C(inout bit<8> x)(H h) {
    Inner(h, (H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}}, (S){h = (H){a = 8w5,b = 8w6},c = 8w7}, (G_bit8){t = 8w8}) i1;
    Inner(g = (G_bit8){t = 8w9}, s = (S){h = (H){a = 8w10,b = 8w11},c = 8w12}, st = (H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}}, h = (H){a = 8w17,b = 8w18}) i2;
    apply {
        i1.apply(x);
        i2.apply(x);
    }
}

control CT(inout bit<8> x);
package Top(CT c);
Top(C((H){a = 8w19,b = 8w20})) main;
