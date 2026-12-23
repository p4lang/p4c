#include <core.p4>

T f<T>(in T x) {
    return x;
}
bit<1> f_0(in bit<1> x) {
    return x;
}
bit<1> f_1(in bit<1> x) {
    return x;
}
void __() {
    f_0(f_1(1w0));
}
struct S<T> {
    T val;
}

struct S_bit8 {
    bit<8> val;
}

U wrap<U>(in S<U> s) {
    return (f<S<U>>(s)).val;
}
bit<8> f_2(in bit<8> x) {
    return x;
}
bit<8> f_3(in bit<8> x) {
    return x;
}
bit<8> nonGeneric(in bit<8> x) {
    return f_2(f_3(x));
}
bit<1> f_4(in bit<1> x) {
    return x;
}
bit<1> f_5(in bit<1> x) {
    return x;
}
U g<U>(in U x) {
    bit<1> b = f_4(f_5(1w0));
    S<U> s = (S<U>){val = f<U>(x)};
    if (b == 1w0) {
        return wrap<U>(s);
    }
    return f<U>(x);
}
bit<8> f_6(in bit<8> x) {
    return x;
}
bit<8> f_7(in bit<8> x) {
    return x;
}
action top_act(inout bit<8> x) {
    x = x + f_6(f_7(8w1));
}
extern Helper {
    Helper();
    abstract bit<8> compute(in bit<8> v);
}

bit<8> f_8(in bit<8> x) {
    return x;
}
bit<8> f_9(in bit<8> x) {
    return x;
}
bit<8> f_10(in bit<8> x) {
    return x;
}
bit<8> f_11(in bit<8> x) {
    return x;
}
bit<1> f_12(in bit<1> x) {
    return x;
}
bit<1> f_13(in bit<1> x) {
    return x;
}
bit<8> f_14(in bit<8> x) {
    return x;
}
bit<8> f_15(in bit<8> x) {
    return x;
}
bit<8> f_16(in bit<8> x) {
    return x;
}
bit<8> f_17(in bit<8> x) {
    return x;
}
bit<8> f_18(in bit<8> x) {
    return x;
}
S_bit8 f_20(in S_bit8 x) {
    return x;
}
bit<8> wrap_0(in S_bit8 s) {
    return f_20(s).val;
}
bit<8> f_19(in bit<8> x) {
    return x;
}
bit<8> g_0(in bit<8> x) {
    bit<1> b = f_4(f_5(1w0));
    S_bit8 s = (S_bit8){val = f_18(x)};
    if (b == 1w0) {
        return wrap_0(s);
    }
    return f_19(x);
}
control C(inout bit<8> out8) {
    Helper() h = {
        bit<8> compute(in bit<8> v) {
            return f_8(f_9(v));
        }
    };
    action local_act(inout bit<8> x) {
        x = x + f_10(f_11(8w1));
    }
    apply {
        bit<1> b = f_12(f_13(1w0));
        out8 = out8 + (bit<8>)b;
        out8 = out8 + f_14(f_15(f_16(8w1)));
        out8 = out8 + nonGeneric(f_17(8w2));
        out8 = out8 + g_0(8w3);
        top_act(out8);
        local_act(out8);
        out8 = out8 + h.compute(8w4);
    }
}

control Proto(inout bit<8> out8);
package Top(Proto p);
Top(C()) main;
