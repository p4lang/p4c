typedef bit<1> T;
extern E {
    E();
    abstract T f<T>(in T a);
}

parser MyParser0() {
    E() ee = {
        T f(in T a) {
            return a;
        }
    };
    state start {
        transition accept;
    }
}

