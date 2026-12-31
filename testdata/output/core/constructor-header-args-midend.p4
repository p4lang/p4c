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
    bit<8> hsVar;
    @name("C_0.i1.copy") H[2] i1_copy;
    @name("C_0.i2.copy") H[2] i2_copy;
    @hidden action constructorheaderargs24() {
        x = x - ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[8w0].a + 8w6 + 8w7 + 8w8;
    }
    @hidden action constructorheaderargs24_0() {
        x = x - ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[8w1].a + 8w6 + 8w7 + 8w8;
    }
    @hidden action constructorheaderargs24_1() {
        x = hsVar;
    }
    @hidden action constructorheaderargs23() {
        x = x + 8w19 + 8w4;
    }
    @hidden action constructorheaderargs24_2() {
        x = x - ((H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}})[8w0].a + 8w11 + 8w12 + 8w9;
    }
    @hidden action constructorheaderargs24_3() {
        x = x - ((H[2]){(H){a = 8w13,b = 8w14},(H){a = 8w15,b = 8w16}})[8w1].a + 8w11 + 8w12 + 8w9;
    }
    @hidden action constructorheaderargs24_4() {
        x = hsVar;
    }
    @hidden action constructorheaderargs23_0() {
        i1_copy[0] = (H){a = 8w1,b = 8w2};
        i1_copy[1] = (H){a = 8w3,b = 8w4};
        x = x + i1_copy[0].a;
        x = x + 8w17 + 8w16;
    }
    @hidden action constructorheaderargs25() {
        i2_copy[0] = (H){a = 8w13,b = 8w14};
        i2_copy[1] = (H){a = 8w15,b = 8w16};
        x = x + i2_copy[0].a;
    }
    @hidden table tbl_constructorheaderargs23 {
        actions = {
            constructorheaderargs23();
        }
        const default_action = constructorheaderargs23();
    }
    @hidden table tbl_constructorheaderargs24 {
        actions = {
            constructorheaderargs24();
        }
        const default_action = constructorheaderargs24();
    }
    @hidden table tbl_constructorheaderargs24_0 {
        actions = {
            constructorheaderargs24_0();
        }
        const default_action = constructorheaderargs24_0();
    }
    @hidden table tbl_constructorheaderargs24_1 {
        actions = {
            constructorheaderargs24_1();
        }
        const default_action = constructorheaderargs24_1();
    }
    @hidden table tbl_constructorheaderargs23_0 {
        actions = {
            constructorheaderargs23_0();
        }
        const default_action = constructorheaderargs23_0();
    }
    @hidden table tbl_constructorheaderargs24_2 {
        actions = {
            constructorheaderargs24_2();
        }
        const default_action = constructorheaderargs24_2();
    }
    @hidden table tbl_constructorheaderargs24_3 {
        actions = {
            constructorheaderargs24_3();
        }
        const default_action = constructorheaderargs24_3();
    }
    @hidden table tbl_constructorheaderargs24_4 {
        actions = {
            constructorheaderargs24_4();
        }
        const default_action = constructorheaderargs24_4();
    }
    @hidden table tbl_constructorheaderargs25 {
        actions = {
            constructorheaderargs25();
        }
        const default_action = constructorheaderargs25();
    }
    apply {
        tbl_constructorheaderargs23.apply();
        if (x == 8w0) {
            tbl_constructorheaderargs24.apply();
        } else if (x == 8w1) {
            tbl_constructorheaderargs24_0.apply();
        } else if (x >= 8w1) {
            tbl_constructorheaderargs24_1.apply();
        }
        tbl_constructorheaderargs23_0.apply();
        if (x == 8w0) {
            tbl_constructorheaderargs24_2.apply();
        } else if (x == 8w1) {
            tbl_constructorheaderargs24_3.apply();
        } else if (x >= 8w1) {
            tbl_constructorheaderargs24_4.apply();
        }
        tbl_constructorheaderargs25.apply();
    }
}

Top(C_0()) main;
