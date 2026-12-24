control Child() {
    apply {
        exit;
    }
}

control C(in bool b) {
    Child() c;
    apply {
        if (b) {
            c.apply();
        } else {
            c.apply();
        }
    }
}

control Entry(in bool b);
package Top(Entry c);
Top(C()) main;
