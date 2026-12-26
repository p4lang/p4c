extern E {
    E();
    abstract void a(inout bit<8> x);
}

E() e = {
    void a(inout bit<8> x) {
        x = x + 1;
    }
};
void __() {
    bit<8> x = 0;
    e.a(x);
    e.a(x);
}
