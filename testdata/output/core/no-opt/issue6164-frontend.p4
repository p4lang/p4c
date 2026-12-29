control I(in bool x, out bool y);
package Top(I c);
control Write(in bool x, out bool y) {
    @name("Write.b") bool b;
    @name("Write.set") action set_0() {
        b = x;
        y = b;
    }
    apply {
        set_0();
    }
}

Top(Write()) main;
