extern void sink(in bit<8> x);
control C();
package P(C c);
control CImpl() {
    apply {
        sink(8w6 & 3);
        sink(6 & 3);
        sink(6 | 3);
        sink(6 ^ 3);
    }
}

P(CImpl()) main;
