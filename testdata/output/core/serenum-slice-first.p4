enum bit<8> E {
    A = 8w0xa5
}

enum int<4> S {
    B = -4s3
}

control C(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s);
package P(C c);
control CImpl(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s) {
    apply {
        hi = 4w0xa;
        lo = 4w0x5;
        mid = 2w0x2;
        s = 4w13;
    }
}

P(CImpl()) main;
