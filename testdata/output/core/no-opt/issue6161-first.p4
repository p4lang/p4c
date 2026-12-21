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
    S s = (S){h = (H){x = 8w1}};
    return s.h.x;
}
bit<8> nested(in bit<8> a) {
    Outer o;
    o.s.h.setValid();
    o.s.h.x = a;
    o.h = o.s.h;
    return o.h.x;
}
bit<8> branches(in bit<8> a) {
    bit<8> result = a;
    if (a == 8w1) {
        S s = (S){h = (H){x = 8w2}};
        result = s.h.x;
    } else {
        S s = (S){h = (H){x = 8w3}};
        result = s.h.x;
    }
    return result;
}
bit<8> tuples(in bit<8> a) {
    tuple<bit<8>, tuple<bit<8>>> t = { 8w4, { a } };
    return t[1][0];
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
