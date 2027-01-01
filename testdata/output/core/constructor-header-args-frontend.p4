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

control CT(inout bit<8> x);
package Top(CT c);
control C_0(inout bit<8> x) {
    @name("C_0.i1.copy") H[2] i1_copy;
    @name("C_0.i2.copy") H[2] i2_copy;
    apply {
        x = x + 8w19 + ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[1].b;
        x = x - ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[x].a + 8w6 + 8w7 + 8w8;
        i1_copy[0].setInvalid();
        i1_copy[1].setInvalid();
        i1_copy = (H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}};
        x = x + i1_copy[0].a;
        x = x + 8w17 + ((H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}})[1].b;
        x = x - ((H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}})[x].a + 8w11 + 8w12 + 8w9;
        i2_copy[0].setInvalid();
        i2_copy[1].setInvalid();
        i2_copy = (H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}};
        x = x + i2_copy[0].a;
    }
}

Top(C_0()) main;
