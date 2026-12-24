control C() {
    apply @hidden {
        exit;
    }
}

control Entry();
package Top(Entry c);
Top(C()) main;
