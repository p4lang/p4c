struct S {
    bit<8> f;
}

struct T {
    int<8> g;
}

control c(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq);
package top(c _c);
control test(out bool eq, out bool ne, out bool neq, out bool seq, out bool ieq) {
    @hidden action structenumalias27() {
        eq = true;
        ne = false;
        neq = true;
        seq = true;
        ieq = true;
    }
    @hidden table tbl_structenumalias27 {
        actions = {
            structenumalias27();
        }
        const default_action = structenumalias27();
    }
    apply {
        tbl_structenumalias27.apply();
    }
}

top(test()) main;
