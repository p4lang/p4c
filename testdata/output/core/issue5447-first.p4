#include <core.p4>

type bit<8> T;
extern void sink(in bit<8> x);
control C() {
    action a(in T e) {
        sink((bit<8>)e);
    }
    table t {
        actions = {
            a((T)8w0);
        }
        const default_action = a((T)8w0);
    }
    apply {
        t.apply();
    }
}

control CT();
package P(CT c);
P(C()) main;
