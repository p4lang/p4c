extern void f<T>(in T x);
extern T id<T>(in T x);
control c() {
    apply {
        f(id({#}));
    }
}

