control Child(inout bit<8> x) {
    apply {
        if (x == 8w0) {
            exit;
        }
        x = 8w1;
    }
}

control C(inout bit<8> x) {
    Child() c;
    apply {
        c.apply(x);
        c.apply(x);
    }
}

control Entry(inout bit<8> x);
package Top(Entry c);
Top(C()) main;
