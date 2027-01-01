header H {
    bit<8> a;
}

extern bit<8> f(in bit<8> v);
extern H g(in H h);
control C(inout bit<8> x, inout bit<8> y, inout H h) {
    @name("C.tmp_1") bit<8> tmp_1;
    @name("C.tmp_6") H tmp_6;
    @hidden action listindex22() {
        x = y;
    }
    @hidden action listindex16() {
        x = y;
        tmp_1 = f(y);
        y = tmp_1;
        y = f(tmp_1);
        f(y);
        y = f(x);
    }
    @hidden action listindex26() {
        y = 8w5;
    }
    @hidden action listindex25() {
        tmp_6 = h;
        g(h);
    }
    @hidden table tbl_listindex16 {
        actions = {
            listindex16();
        }
        const default_action = listindex16();
    }
    @hidden table tbl_listindex22 {
        actions = {
            listindex22();
        }
        const default_action = listindex22();
    }
    @hidden table tbl_listindex25 {
        actions = {
            listindex25();
        }
        const default_action = listindex25();
    }
    @hidden table tbl_listindex26 {
        actions = {
            listindex26();
        }
        const default_action = listindex26();
    }
    apply {
        tbl_listindex16.apply();
        if (8w3 == x) {
            tbl_listindex22.apply();
        }
        tbl_listindex25.apply();
        if (tmp_6.isValid()) {
            tbl_listindex26.apply();
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y, inout H h);
package Top(CT c);
Top(C()) main;
