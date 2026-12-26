extern E {
    E();
    abstract void a(inout bit<8> x);
}

E() e = {
    void a(inout bit<8> x) {
        x = x + 8w1;
    }
};
void __() {
    @name("x") bit<8> x_0;
    x_0 = 8w0;
    e.a(x_0);
    e.a(x_0);
}
