control I(in bool x, out bool y);
package Top(I c);
control Write(in bool x, out bool y) {
    @name("Write.set") action set_0() {
        y = x;
    }
    @hidden table tbl_set {
        actions = {
            set_0();
        }
        const default_action = set_0();
    }
    apply {
        tbl_set.apply();
    }
}

Top(Write()) main;
