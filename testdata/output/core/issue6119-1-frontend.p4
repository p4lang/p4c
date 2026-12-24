control C(inout bit<8> x) {
    apply {
        if (x == 8w0) {
            exit;
        } else {
            x = 8w1;
        }
        if (x == 8w0) {
            exit;
        } else {
            x = 8w1;
        }
    }
}

control Entry(inout bit<8> x);
package Top(Entry c);
Top(C()) main;
