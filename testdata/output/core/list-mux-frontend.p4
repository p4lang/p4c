extern bit<8> f(in bit<8> v);
control C(inout bit<8> x, in bit<8> y, in bool b) {
    @name("C.tmp") tuple<bit<8>, bit<8>> tmp;
    @name("C.tmp_0") bit<8> tmp_0;
    @name("C.tmp_1") bit<8> tmp_1;
    @name("C.tmp_2") bit<8> tmp_2;
    apply {
        if ((b ? { x, y } : { 8w3, 8w4 }) == { y, 8w2 }) {
            x = 8w1;
        }
        if ({ x, 8w5 } != (b ? { y, 8w6 } : { 8w7, x })) {
            x = 8w2;
        }
        if (b) {
            tmp_0 = 8w1;
            tmp_2 = f(x);
            tmp_1 = tmp_2;
            tmp = { tmp_0, tmp_1 };
        } else {
            tmp = { 8w3, y };
        }
        x = tmp[1];
    }
}

control CT(inout bit<8> x, in bit<8> y, in bool b);
package Top(CT c);
Top(C()) main;
