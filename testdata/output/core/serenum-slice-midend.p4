control C(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s);
package P(C c);
control CImpl(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s) {
    @hidden action serenumslice20() {
        hi = 4w0xa;
        lo = 4w0x5;
        mid = 2w0x2;
        s = 4w13;
    }
    @hidden table tbl_serenumslice20 {
        actions = {
            serenumslice20();
        }
        const default_action = serenumslice20();
    }
    apply {
        tbl_serenumslice20.apply();
    }
}

P(CImpl()) main;
