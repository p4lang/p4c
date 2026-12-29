struct S {
    bit<8>  a;
    bit<16> b;
}

struct N {
    S    s;
    bool f;
}

struct Results {
    bool s1_eq_s1;
    bool s1_eq_s2;
    bool s1_ne_s2;
    bool s1_ne_s1;
    bool s1_eq_named;
    bool s1_eq_positional;
    bool n1_eq_n3;
    bool n1_ne_n3;
    bool n1_s_eq_s1;
    bool n3_s_eq_s1;
    bool s1_eq_reordered;
    bool s1_ne_reordered;
    bool n1_eq_reordered;
    bool a_eq_1;
    bool eq_1_a;
    bool b_ne_3;
    bool a_lt_5;
    bool a_gt_1;
    bool a_ge_2;
    bool nested_le_and_flag;
}

control c(out Results r);
package top(c _c);
control test(out Results r) {
    @hidden action structcompare57() {
        r.s1_eq_s1 = true;
        r.s1_eq_s2 = false;
        r.s1_ne_s2 = true;
        r.s1_ne_s1 = false;
        r.s1_eq_named = true;
        r.s1_eq_positional = false;
        r.n1_eq_n3 = false;
        r.n1_ne_n3 = true;
        r.n1_s_eq_s1 = true;
        r.n3_s_eq_s1 = false;
        r.s1_eq_reordered = true;
        r.s1_ne_reordered = false;
        r.n1_eq_reordered = true;
        r.a_eq_1 = true;
        r.eq_1_a = true;
        r.b_ne_3 = true;
        r.a_lt_5 = true;
        r.a_gt_1 = false;
        r.a_ge_2 = false;
        r.nested_le_and_flag = true;
    }
    @hidden table tbl_structcompare57 {
        actions = {
            structcompare57();
        }
        const default_action = structcompare57();
    }
    apply {
        tbl_structcompare57.apply();
    }
}

top(test()) main;
