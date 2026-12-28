T identity<T>(in T x) {
    return x;
}
bit<8> identity_0(in bit<8> x) {
    return x;
}
action copy(in bit<8> x, out bit<8> y) {
    y = identity_0(x);
}
control C(in bit<8> x, out bit<8> y) {
    apply {
        copy(x, y);
    }
}

control Proto(in bit<8> x, out bit<8> y);
package Top(Proto c);
Top(C()) main;
