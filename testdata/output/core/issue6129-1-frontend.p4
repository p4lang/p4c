#include <core.p4>

control C(in bit<8> k, out bit<8> tag) {
    @name("C.setTag") action setTag() {
        tag = 8w117;
    }
    @name("C.overwrite") action overwrite() {
        tag = 8w202;
    }
    @name("C.overwrite") action overwrite_1() {
        tag = 8w202;
    }
    @name("C.other") action other() {
    }
    @name("C.t") table t_0 {
        key = {
            k: exact @name("k");
        }
        actions = {
            other();
            setTag();
        }
        default_action = other();
    }
    apply {
        overwrite();
        t_0.apply();
        if (k == 8w1) {
            overwrite_1();
        }
    }
}

control Pipe(in bit<8> k, out bit<8> tag);
package Top(Pipe c);
Top(C()) main;
