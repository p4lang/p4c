header H {
    bit<8> x;
}

struct S {
    H h;
}

struct Outer {
    S s;
    H h;
}

bit<8> value() {
    return 8w1;
}
bit<8> nested(in bit<8> a) {
    H o_0_s_h;
    H o_0_h;
    o_0_s_h.setInvalid();
    o_0_s_h.setValid();
    o_0_s_h.x = a;
    o_0_h = o_0_s_h;
    return o_0_h.x;
}
bit<8> branches(in bit<8> a) {
    @name("result") bit<8> result_0;
    if (a == 8w1) {
        result_0 = 8w2;
    } else {
        result_0 = 8w3;
    }
    return result_0;
}
struct tuple_0 {
    bit<8> f0;
}

struct tuple_1 {
    bit<8>  f0;
    tuple_0 f1;
}

bit<8> tuples(in bit<8> a) {
    return a;
}
control C(inout bit<8> y);
package Top(C c);
control Write(inout bit<8> y) {
    @hidden action issue6161l57() {
        y = value();
        y = nested(y);
        y = branches(y);
        y = tuples(y);
    }
    @hidden table tbl_issue6161l57 {
        actions = {
            issue6161l57();
        }
        const default_action = issue6161l57();
    }
    apply {
        tbl_issue6161l57.apply();
    }
}

Top(Write()) main;
