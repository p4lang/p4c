control C(in bool b) {
    apply {
        if (b) {
            exit;
        } else {
            exit;
        }
    }
}

control Entry(in bool b);
package Top(Entry c);
Top(C()) main;
