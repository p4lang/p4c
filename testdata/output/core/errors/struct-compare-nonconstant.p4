struct S {
    bit<8> a;
}

control c(out bool o);
package top(c _c);
control test(out bool o) {
    apply {
        S v = {a = 1};
        const bool r = v.a == 1;
        o = r;
    }
}

top(test()) main;
