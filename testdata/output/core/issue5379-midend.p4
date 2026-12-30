struct s {
    bit<1> f0;
    bit<1> f1;
}

extern bit<1> ext();
control C();
control c() {
    @name("c.a1") action a1() {
        ext();
        ext();
    }
    @name("c.t") table t_0 {
        actions = {
            a1();
        }
        default_action = a1();
    }
    apply {
        t_0.apply();
    }
}

package P(C c);
P(c()) main;
