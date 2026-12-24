control C(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s, inout bit<4> fhi, inout bit<4> flo);
package P(C c);
control CImpl(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s, inout bit<4> fhi, inout bit<4> flo) {
    @hidden action serenumslice27() {
        hi = 4w0xa;
        lo = 4w0x5;
        mid = 2w0x2;
        s = 4w13;
        fhi = 4w0xa;
        flo = 4w0x5;
    }
    @hidden table tbl_serenumslice27 {
        actions = {
            serenumslice27();
        }
        const default_action = serenumslice27();
    }
    apply {
        tbl_serenumslice27.apply();
    }
}

P(CImpl()) main;
