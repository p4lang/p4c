extern bit<8> f(in bit<8> v);
control C(inout bit<8> x, inout bit<8> y) {
    apply {
        x = y;
        y = { x, f(y) }[1];
        y = f(y);
        y = f({ x, f(y) }[0]);
        if (8w3 == x) {
            x = y;
        }
    }
}

control CT(inout bit<8> x, inout bit<8> y);
package Top(CT c);
Top(C()) main;
