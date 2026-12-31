struct Inner {
    bit<8> f;
}

struct Outer {
    Inner i;
}

extern Outer get();
control C(inout Outer o, out bit<8> x) {
    apply {
        o = get();
        x = get().i.f;
    }
}

control CT(inout Outer o, out bit<8> x);
package Top(CT c);
Top(C()) main;
