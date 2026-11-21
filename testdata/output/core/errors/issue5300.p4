bool f(int a, int b) {
    return a ^ b == 0;
}
extern void g(in bool t);
control C(int a, int b);
package P(C c);
control CImpl(int a, int b) {
    apply {
        bool local = f(a, b);
        g(local);
    }
}

P(CImpl()) main;
