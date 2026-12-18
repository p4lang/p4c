struct S {
}

extern E {
    E(list<S> data="ParserInvalidArgument");
}

control C();
package P(C c);
control MyC() {
    apply {
    }
}

P(MyC()) main;
