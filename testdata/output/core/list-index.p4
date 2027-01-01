header H {
    bit<8> a;
}

extern bit<8> f(in bit<8> v);
extern H g(in H h);
control C(inout bit<8> x, inout bit<8> y, inout H h) {
    apply {
        x = { y, 8w2 }[0];
        y = { x, f(y) }[1];
        y = f({ x, y }[1]);
        y = f({ x, f(y) }[0]);
        if ({ { x, 8w3 }, y }[0][1] == x) {
            x = { 8w4, { y, x } }[1][0];
        }
        if ({ h, g(h) }[0].isValid()) {
            y = 8w5;
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y, inout H h);
package Top(CT c);
Top(C()) main;
