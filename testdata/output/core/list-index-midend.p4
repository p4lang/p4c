extern bit<8> f(in bit<8> v);
control C(inout bit<8> x, inout bit<8> y) {
    @name("C.tmp_1") bit<8> tmp_1;
    @hidden action listindex17() {
        x = y;
    }
    @hidden action listindex11() {
        x = y;
        tmp_1 = f(y);
        y = tmp_1;
        y = f(tmp_1);
        f(y);
        y = f(x);
    }
    @hidden table tbl_listindex11 {
        actions = {
            listindex11();
        }
        const default_action = listindex11();
    }
    @hidden table tbl_listindex17 {
        actions = {
            listindex17();
        }
        const default_action = listindex17();
    }
    apply {
        tbl_listindex11.apply();
        if (8w3 == x) {
            tbl_listindex17.apply();
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y);
package Top(CT c);
Top(C()) main;
