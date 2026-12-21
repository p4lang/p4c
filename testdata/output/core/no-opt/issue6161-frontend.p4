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
    bool hasReturned = false;
    bit<8> retval;
    @name("s") S s_0;
    s_0 = (S){h = (H){x = 8w1}};
    {
        hasReturned = true;
        retval = s_0.h.x;
    }
    return retval;
}
bit<8> nested(in bit<8> a) {
    bool hasReturned_0 = false;
    bit<8> retval_0;
    @name("o") Outer o_0;
    o_0.s.h.setInvalid();
    o_0.h.setInvalid();
    o_0.s.h.setValid();
    o_0.s.h.x = a;
    o_0.h = o_0.s.h;
    {
        hasReturned_0 = true;
        retval_0 = o_0.h.x;
    }
    return retval_0;
}
bit<8> branches(in bit<8> a) {
    bool hasReturned_1 = false;
    bit<8> retval_1;
    @name("result") bit<8> result_0;
    @name("s") S s_1;
    @name("s") S s_2;
    if (a == 8w1) {
        s_1 = (S){h = (H){x = 8w2}};
        result_0 = s_1.h.x;
    } else {
        s_2 = (S){h = (H){x = 8w3}};
        result_0 = s_2.h.x;
    }
    {
        hasReturned_1 = true;
        retval_1 = result_0;
    }
    return retval_1;
}
bit<8> tuples(in bit<8> a) {
    bool hasReturned_2 = false;
    bit<8> retval_2;
    @name("t") tuple<bit<8>, tuple<bit<8>>> t_0;
    t_0 = { 8w4, { a } };
    {
        hasReturned_2 = true;
        retval_2 = t_0[1][0];
    }
    return retval_2;
}
control C(inout bit<8> y);
package Top(C c);
control Write(inout bit<8> y) {
    apply {
        y = value();
        y = nested(y);
        y = branches(y);
        y = tuples(y);
    }
}

Top(Write()) main;
