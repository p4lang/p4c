#include <core.p4>

header h1_t {
    bit<8> f1;
}

header h2_t {
    bit<8> f2;
}

struct S {
    h1_t hu_h1;
    h2_t hu_h2;
}

control C(inout S s, in bit<8> k, out bool v) {
    h1_t ih_h1;
    h2_t ih_h2;
    h1_t ih_0_h1;
    h2_t ih_0_h2;
    @name("C.a") action a() {
        h1_t tmp;
        h2_t tmp_0;
        tmp = ih_h1;
        tmp_0 = ih_h2;
        s.hu_h1.setInvalid();
        s.hu_h2.setInvalid();
        if (tmp.isValid()) {
            s.hu_h1 = tmp;
        }
        if (tmp_0.isValid()) {
            s.hu_h2 = tmp_0;
        }
    }
    @name("C.a") action a_1() {
        h1_t tmp_1;
        h2_t tmp_2;
        tmp_1 = ih_0_h1;
        tmp_2 = ih_0_h2;
        s.hu_h1.setInvalid();
        s.hu_h2.setInvalid();
        if (tmp_1.isValid()) {
            s.hu_h1 = tmp_1;
        }
        if (tmp_2.isValid()) {
            s.hu_h2 = tmp_2;
        }
    }
    @name("C.t1") table t1_0 {
        actions = {
            a();
        }
        default_action = a();
    }
    @name("C.t2") table t2_0 {
        key = {
            k: exact @name("k");
        }
        actions = {
            a_1();
        }
        default_action = a_1();
    }
    @hidden action issue5873invalidheaderunion35() {
        bit<32> tmp_3;
        tmp_3 = 32w0;
        if (s.hu_h1.isValid()) {
            tmp_3 = tmp_3 + 32w1;
        }
        if (s.hu_h2.isValid()) {
            tmp_3 = tmp_3 + 32w1;
        }
        v = tmp_3 == 32w1;
    }
    @hidden table tbl_issue5873invalidheaderunion35 {
        actions = {
            issue5873invalidheaderunion35();
        }
        const default_action = issue5873invalidheaderunion35();
    }
    apply {
        t1_0.apply();
        tbl_issue5873invalidheaderunion35.apply();
        t2_0.apply();
    }
}

control proto(inout S s, in bit<8> k, out bool v);
package top(proto p);
top(C()) main;
