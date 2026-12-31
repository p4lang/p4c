extern bit<8> f(in bit<8> v);
struct tuple_0 {
    bit<8> f0;
    bit<8> f1;
}

control C(inout bit<8> x, in bit<8> y, in bool b) {
    @name("C.tmp") tuple_0 tmp;
    @name("C.tmp_2") bit<8> tmp_2;
    @hidden action listmux12() {
        x = 8w1;
    }
    @hidden action listmux15() {
        x = 8w2;
    }
    @hidden action listmux18() {
        tmp_2 = f(x);
        tmp.f0 = 8w1;
        tmp.f1 = tmp_2;
    }
    @hidden action listmux18_0() {
        tmp.f0 = 8w3;
        tmp.f1 = y;
    }
    @hidden action listmux18_1() {
        x = tmp.f1;
    }
    @hidden table tbl_listmux12 {
        actions = {
            listmux12();
        }
        const default_action = listmux12();
    }
    @hidden table tbl_listmux15 {
        actions = {
            listmux15();
        }
        const default_action = listmux15();
    }
    @hidden table tbl_listmux18 {
        actions = {
            listmux18();
        }
        const default_action = listmux18();
    }
    @hidden table tbl_listmux18_0 {
        actions = {
            listmux18_0();
        }
        const default_action = listmux18_0();
    }
    @hidden table tbl_listmux18_1 {
        actions = {
            listmux18_1();
        }
        const default_action = listmux18_1();
    }
    apply {
        if ((b ? x : 8w3) == y && (b ? y : 8w4) == 8w2) {
            tbl_listmux12.apply();
        }
        if (x == (b ? y : 8w7) && 8w5 == (b ? 8w6 : x)) {
            ;
        } else {
            tbl_listmux15.apply();
        }
        if (b) {
            tbl_listmux18.apply();
        } else {
            tbl_listmux18_0.apply();
        }
        tbl_listmux18_1.apply();
    }
}

control CT(inout bit<8> x, in bit<8> y, in bool b);
package Top(CT c);
Top(C()) main;
