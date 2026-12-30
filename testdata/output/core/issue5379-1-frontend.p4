header H {
    bit<8> a;
}

extern bit<8> ext(inout bit<8> z);
control C(inout bit<8> x, inout bit<8> y, inout H[2] h);
control c(inout bit<8> x, inout bit<8> y, inout H[2] h) {
    @name("c.v") bit<8> v_0;
    @name("c.tmp") bit<8> tmp_13;
    @name("c.tmp_0") bit<8> tmp_14;
    @name("c.tmp_1") bit<8> tmp_15;
    @name("c.tmp_2") bit<8> tmp_16;
    @name("c.z_0") bit<8> z_3;
    @name("c.retval") bit<8> retval;
    @name("c.inlinedRetval") bit<8> inlinedRetval_2;
    @name("c.z_1") bit<8> z_4;
    @name("c.retval") bit<8> retval_1;
    @name("c.inlinedRetval_0") bit<8> inlinedRetval_3;
    @name("c.v") bit<8> v_1;
    @name("c.tmp_3") bit<8> tmp_17;
    @name("c.tmp_4") bit<8> tmp_18;
    @name("c.z_2") bit<8> z_5;
    @name("c.retval") bit<8> retval_2;
    @name("c.inlinedRetval_1") bit<8> inlinedRetval_4;
    @name("c.tmp_6") bit<8> tmp_20;
    @name("c.tmp_7") bit<8> tmp_21;
    @name("c.v") bit<8> v_8;
    @name("c.tmp_idx") bit<8> tmp_idx_0;
    @name("c.tmp_9") bit<8> tmp_23;
    @name("c.tmp_10") bit<8> tmp_24;
    @name("c.tmp_11") bit<8> tmp_25;
    @name("c.tmp_12") bit<8> tmp_26;
    @name("c.set") action set_1() {
        z_3 = x;
        z_3 = z_3 + 8w1;
        retval = z_3;
        x = z_3;
        inlinedRetval_2 = retval;
        tmp_14 = inlinedRetval_2;
        tmp_13 = tmp_14;
        z_4 = x;
        z_4 = z_4 + 8w1;
        retval_1 = z_4;
        x = z_4;
        inlinedRetval_3 = retval_1;
        tmp_15 = inlinedRetval_3;
        tmp_16 = tmp_13 - tmp_15;
        v_0 = tmp_16;
        y = v_0;
    }
    @name("c.set") action set_2() {
        if (x == 8w1) {
            z_5 = x;
            z_5 = z_5 + 8w1;
            retval_2 = z_5;
            x = z_5;
            inlinedRetval_4 = retval_2;
            tmp_18 = inlinedRetval_4;
            tmp_17 = tmp_18;
        } else {
            tmp_17 = y;
        }
        v_1 = tmp_17;
        y = v_1;
    }
    @name("c.unused") action unused() {
        if (x == 8w1) {
            tmp_20 = ext(x);
        } else {
            ;
        }
    }
    @name("c.unused") action unused_1() {
        tmp_21 = ext(x);
    }
    @name("c.add") action add() {
        tmp_24 = ext(x);
        tmp_23 = tmp_24;
        tmp_25 = ext(x);
        tmp_26 = tmp_23 - tmp_25;
        tmp_idx_0 = tmp_26;
        v_8 = h[tmp_idx_0].a;
        v_8 = v_8 + 8w1;
        h[tmp_idx_0].a = v_8;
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
