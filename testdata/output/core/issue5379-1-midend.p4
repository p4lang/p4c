header H {
    bit<8> a;
}

extern bit<8> ext(inout bit<8> z);
control C(inout bit<8> x, inout bit<8> y, inout H[2] h);
control c(inout bit<8> x, inout bit<8> y, inout H[2] h) {
    @name("c.retval") bit<8> retval;
    @name("c.retval") bit<8> retval_1;
    @name("c.tmp_3") bit<8> tmp_17;
    @name("c.retval") bit<8> retval_2;
    @name("c.tmp_10") bit<8> tmp_24;
    @name("c.tmp_11") bit<8> tmp_25;
    @name("c.set") action set_1() {
        retval = x + 8w1;
        x = x + 8w1;
        retval_1 = x + 8w1;
        x = x + 8w1;
        y = retval - retval_1;
    }
    @name("c.set") action set_2() {
        if (x == 8w1) {
            retval_2 = x + 8w1;
            x = x + 8w1;
            tmp_17 = retval_2;
        } else {
            tmp_17 = y;
        }
        y = tmp_17;
    }
    @name("c.unused") action unused() {
        if (x == 8w1) {
            ext(x);
        } else {
            ;
        }
    }
    @name("c.unused") action unused_1() {
        ext(x);
    }
    bit<8> hsiVar;
    @name("c.add") action add() {
        tmp_24 = ext(x);
        tmp_25 = ext(x);
        hsiVar = tmp_24 - tmp_25;
        if (hsiVar == 8w0) {
            h[8w0].a = h[8w0].a + 8w1;
        } else if (hsiVar == 8w1) {
            h[8w1].a = h[8w1].a + 8w1;
        }
    }
    @name("c.order") table order_0 {
        actions = {
            set_1();
        }
        default_action = set_1();
    }
    @name("c.conditional") table conditional_0 {
        actions = {
            set_2();
        }
        default_action = set_2();
    }
    @name("c.conditional_unused") table conditional_unused_0 {
        actions = {
            unused();
        }
        default_action = unused();
    }
    @name("c.nested") table nested_0 {
        actions = {
            unused_1();
        }
        default_action = unused_1();
    }
    @name("c.index") table index_0 {
        actions = {
            add();
        }
        default_action = add();
    }
    apply {
        order_0.apply();
        conditional_0.apply();
        conditional_unused_0.apply();
        nested_0.apply();
        index_0.apply();
    }
}

package P(C c);
P(c()) main;
