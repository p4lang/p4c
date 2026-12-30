header H {
    bit<8> a;
}

extern bit<8> ext(inout bit<8> z);
bit<8> inc(inout bit<8> z) {
    z = z + 8w1;
    return z;
}
control C(inout bit<8> x, inout bit<8> y, inout H[2] h);
control c(inout bit<8> x, inout bit<8> y, inout H[2] h) {
    action set(in bit<8> v) {
        y = v;
    }
    action unused(in bit<8> v) {
    }
    action add(inout bit<8> v) {
        v = v + 8w1;
    }
    table order {
        actions = {
            set(inc(x) - inc(x));
        }
        default_action = set(inc(x) - inc(x));
    }
    table conditional {
        actions = {
            set((x == 8w1 ? inc(x) : y));
        }
        default_action = set((x == 8w1 ? inc(x) : y));
    }
    table conditional_unused {
        actions = {
            unused((x == 8w1 ? ext(x) : 8w0));
        }
        default_action = unused((x == 8w1 ? ext(x) : 8w0));
    }
    table nested {
        actions = {
            unused(ext(x) + x);
        }
        default_action = unused(ext(x) + x);
    }
    table index {
        actions = {
            add(h[ext(x) - ext(x)].a);
        }
        default_action = add(h[ext(x) - ext(x)].a);
    }
    apply {
        order.apply();
        conditional.apply();
        conditional_unused.apply();
        nested.apply();
        index.apply();
    }
}

package P(C c);
P(c()) main;
