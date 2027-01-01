struct Inner {
    bit<8> f;
}

struct Outer {
    Inner i;
}

extern Outer get();
control C(inout Outer o, out bit<8> x) {
    @name("C.tmp") Outer tmp;
    apply {
        o = get();
        tmp = get();
        x = tmp.i.f;
    }
}

control CT(inout Outer o, out bit<8> x);
package Top(CT c);
Top(C()) main;
