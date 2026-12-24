extern E<V> {
    E(V param);
    abstract void run<A, B>();
}

control c() {
    E({f = 5}) e;
    apply {
        e.run();
    }
}

