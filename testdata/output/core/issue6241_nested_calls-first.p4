extern E {
    E();
    abstract void a();
    abstract void b();
}

E() e = {
    void a() {
        this.b();
    }
    void b() {
    }
};
void __() {
    e.a();
}
