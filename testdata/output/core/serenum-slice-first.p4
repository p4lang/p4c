enum bit<8> E {
    A = 8w0xa5
}

enum int<4> S {
    B = -4s3
}

enum bit<4> F {
    HI = 4w0xa,
    LO = 4w0x5
}

control C(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s, inout bit<4> fhi, inout bit<4> flo);
package P(C c);
control CImpl(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s, inout bit<4> fhi, inout bit<4> flo) {
    apply {
        hi = 4w0xa;
        lo = 4w0x5;
        mid = 2w0x2;
        s = 4w13;
        fhi = F.HI;
        flo = F.LO;
    }
}

P(CImpl()) main;
