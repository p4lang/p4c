header H {
    bit<8> a;
    bit<8> b;
}

struct S {
    H[2]   st;
    bit<8> c;
}

const H invalid = (H){#};
const H[2] st = (H[2]){(H){a = 8w1,b = 8w2},(H){a = 8w3,b = 8w4}};
const H[2] partial = (H[2]){(H){a = 8w5,b = 8w6},(H){#}};
const S s = (S){st = (H[2]){(H){a = 8w7,b = 8w8},(H){a = 8w9,b = 8w10}},c = 8w11};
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
