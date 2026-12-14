header h {
}

bool f() {
    return ((h){  }).isValid<bit<8>>();
}
bool g() {
    return ((h){#}).isValid(1w1);
}
control C();
package P(C c);
control CImpl() {
    apply {
        f();
        g();
    }
}

P(CImpl()) main;
