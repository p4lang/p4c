header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H[2]   st;
    bit<8> c;
}

control C(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b) {
    apply {
        x = 8w22;
        x = x + ((H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}})[i].a;
        b = h == (H){#};
        h = (H){#};
        hs = (H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}};
        hs[1] = (H){#};
    }
}

control CT(inout H[2] hs, inout H h, in bit<8> i, inout bit<8> x, out bool b);
package Top(CT c);
Top(C()) main;
