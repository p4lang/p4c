extern bit<8> f(in bit<8> v);
control C(inout bit<8> x, inout bit<8> y) {
    @name("C.tmp") bit<8> tmp;
    @name("C.tmp_0") bit<8> tmp_0;
    @name("C.tmp_1") bit<8> tmp_1;
    @name("C.tmp_2") bit<8> tmp_2;
    @name("C.tmp_3") bit<8> tmp_3;
    @name("C.tmp_4") bit<8> tmp_4;
    @name("C.tmp_5") bit<8> tmp_5;
    apply {
        x = y;
        tmp = x;
        tmp_1 = f(y);
        tmp_0 = tmp_1;
        y = { tmp, tmp_0 }[1];
        y = f(y);
        tmp_2 = x;
        tmp_4 = f(y);
        tmp_3 = tmp_4;
        tmp_5 = { tmp_2, tmp_3 }[0];
        y = f(tmp_5);
        if (8w3 == x) {
            x = y;
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y);
package Top(CT c);
Top(C()) main;
