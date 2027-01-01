header H {
    bit<8> a;
}

extern bit<8> f(in bit<8> v);
extern H g(in H h);
control C(inout bit<8> x, inout bit<8> y, inout H h) {
    @name("C.tmp") bit<8> tmp;
    @name("C.tmp_0") bit<8> tmp_0;
    @name("C.tmp_1") bit<8> tmp_1;
    @name("C.tmp_2") bit<8> tmp_2;
    @name("C.tmp_3") bit<8> tmp_3;
    @name("C.tmp_4") bit<8> tmp_4;
    @name("C.tmp_5") bit<8> tmp_5;
    @name("C.tmp_6") H tmp_6;
    @name("C.tmp_7") H tmp_7;
    @name("C.tmp_8") H tmp_8;
    @name("C.tmp_9") bool tmp_9;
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
        tmp_6 = h;
        tmp_8 = g(h);
        tmp_7 = tmp_8;
        tmp_9 = { tmp_6, tmp_7 }[0].isValid();
        if (tmp_9) {
            y = 8w5;
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y, inout H h);
package Top(CT c);
Top(C()) main;
