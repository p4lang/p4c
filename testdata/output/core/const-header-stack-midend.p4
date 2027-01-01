header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H[2]   st;
    bit<8> c;
}

control C(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b) {
    bit<8> hsVar;
    H ih;
    H ih_0;
    H ih_1;
    @hidden action constheaderstack25() {
        x = ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[8w0].a + 8w22;
    }
    @hidden action constheaderstack25_0() {
        x = ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[8w1].a + 8w22;
    }
    @hidden action constheaderstack25_1() {
        x = hsVar;
    }
    @hidden action constheaderstack17() {
        ih.setInvalid();
        ih_0.setInvalid();
        ih_1.setInvalid();
        x = 8w22;
    }
    @hidden action constheaderstack26() {
        b = !h.isValid() && !ih.isValid() || h.isValid() && ih.isValid() && h.a == ih.a && h.b == ih.b;
        h = ih_0;
        hs[0] = (H){a = 8w1,b = 8w2};
        hs[1] = (H){a = 8w3,b = 8w4};
        hs[1] = ih_1;
    }
    @hidden table tbl_constheaderstack17 {
        actions = {
            constheaderstack17();
        }
        const default_action = constheaderstack17();
    }
    @hidden table tbl_constheaderstack25 {
        actions = {
            constheaderstack25();
        }
        const default_action = constheaderstack25();
    }
    @hidden table tbl_constheaderstack25_0 {
        actions = {
            constheaderstack25_0();
        }
        const default_action = constheaderstack25_0();
    }
    @hidden table tbl_constheaderstack25_1 {
        actions = {
            constheaderstack25_1();
        }
        const default_action = constheaderstack25_1();
    }
    @hidden table tbl_constheaderstack26 {
        actions = {
            constheaderstack26();
        }
        const default_action = constheaderstack26();
    }
    apply {
        tbl_constheaderstack17.apply();
        if (i == 8w0) {
            tbl_constheaderstack25.apply();
        } else if (i == 8w1) {
            tbl_constheaderstack25_0.apply();
        } else if (i >= 8w1) {
            tbl_constheaderstack25_1.apply();
        }
        tbl_constheaderstack26.apply();
    }
}

control CT(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b);
package Top(CT c);
Top(C()) main;
