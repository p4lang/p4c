extern E {
    E();
    abstract void a();
}

E() e = {
    void a() {
        this.a();
    }
};
void __() {
    e.a();
}
