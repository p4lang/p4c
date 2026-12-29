control C(in bit<8> x, out bit<8> y) {
    @name(".copy") action copy_0() {
        y = x;
    }
    @hidden table tbl_copy {
        actions = {
            copy_0();
        }
        const default_action = copy_0();
    }
    apply {
        tbl_copy.apply();
    }
}

control Proto(in bit<8> x, out bit<8> y);
package Top(Proto c);
Top(C()) main;
