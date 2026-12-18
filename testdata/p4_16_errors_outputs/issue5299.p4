header h {
}

bool f() {
    return ((h){  }).isValid(_);
}
control C();
package P(C c);
control CImpl() {
    apply {
        f();
    }
}

P(CImpl()) main;
