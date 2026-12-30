struct s {
    bit<1> f0;
    bit<1> f1;
}

extern bit<1> ext();
control C();
control c() {
    action a1(in s v) {
    }
    table t {
        actions = {
            a1({ ext(), ext() });
        }
        default_action = a1({ ext(), .ext() });
    }
    apply {
        t.apply();
    }
}

package P(C c);
P(c()) main;
