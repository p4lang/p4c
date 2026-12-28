control C(in bit<8> x, out bit<8> y) {
    @name("C.x") bit<8> x_2;
    @name("C.y") bit<8> y_0;
    @name("C.x_0") bit<8> x_3;
    @name("C.retval") bit<8> retval;
    @name("C.inlinedRetval") bit<8> inlinedRetval_0;
    @name(".copy") action copy_0() {
        x_2 = x;
        x_3 = x_2;
        retval = x_3;
        inlinedRetval_0 = retval;
        y_0 = inlinedRetval_0;
        y = y_0;
    }
    apply {
        copy_0();
    }
}

control Proto(in bit<8> x, out bit<8> y);
package Top(Proto c);
Top(C()) main;
