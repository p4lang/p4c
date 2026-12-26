struct S {
    bit<8>  a;
    bit<16> b;
}

struct N {
    S    s;
    bool f;
}

const S s1 = {a = 1,b = 2};
const S s2 = {a = 1,b = 3};
const S s1r = {b = 2,a = 1};
const N n1 = {s = {a = 1,b = 2},f = true};
const N n2 = {f = true,s = {b = 2,a = 1}};
const N n3 = {s = {a = 1,b = 3},f = true};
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
    apply {
        r.s1_eq_s1 = s1 == s1;
        r.s1_eq_s2 = s1 == s2;
        r.s1_ne_s2 = s1 != s2;
        r.s1_ne_s1 = s1 != s1;
        r.s1_eq_named = s1 == {a = 1,b = 2};
        r.s1_eq_positional = s1 == { 1, 3 };
        r.n1_eq_n3 = n1 == n3;
        r.n1_ne_n3 = n1 != n3;
        r.n1_s_eq_s1 = n1.s == s1;
        r.n3_s_eq_s1 = n3.s == s1;
        r.s1_eq_reordered = s1 == s1r;
        r.s1_ne_reordered = s1 != s1r;
        r.n1_eq_reordered = n1 == n2;
        r.a_eq_1 = s1.a == 1;
        r.eq_1_a = 1 == s1.a;
        r.b_ne_3 = s1.b != 3;
        r.a_lt_5 = s1.a < 5;
        r.a_gt_1 = s1.a > 1;
        r.a_ge_2 = s1.a >= 2;
        r.nested_le_and_flag = n1.s.b <= 2 && n1.f;
    }
}

top(test()) main;
