#include <core.p4>

extern bit<8> f(in bit<8> i);
extern bit<8> f(in bit<8> i, in bit<8> j);
struct S {
    bit<8> f;
    bit<8> g;
}

control c(inout bit<8> x, inout bit<8> y) {
    @name("c.s") S s_0;
    @name("c.value") action value(@name("d") bit<8> d) {
        f(y);
    }
    @name("c.array") action array() {
    }
    @name("c.pair") action pair() {
        s_0 = (S){f = y,g = 8w0};
        x = s_0.f + s_0.g;
    }
    @name("c.overloaded") table overloaded_0 {
        key = {
            y: exact @name("y");
        }
        actions = {
            value();
        }
        default_action = value(8w3);
        const entries = {
                        8w1 : value(8w4);
        }
    }
    @name("c.array_argument") table array_argument_0 {
        actions = {
            array();
        }
        default_action = array();
    }
    @name("c.default_fields") table default_fields_0 {
        actions = {
            pair();
        }
        default_action = pair();
    }
    apply {
        overloaded_0.apply();
        array_argument_0.apply();
        default_fields_0.apply();
    }
}

control proto(inout bit<8> x, inout bit<8> y);
package top(proto p);
top(c()) main;
