const bool tmp = 1 != 4w2[7:0];
extern void sink(in bool b);
control C();
package P(C c);
control CImpl() {
    apply {
        sink(tmp);
    }
}

P(CImpl()) main;
