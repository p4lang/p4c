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
    @hidden table tbl_overwrite {
        actions = {
            overwrite();
        }
        const default_action = overwrite();
    }
    @hidden table tbl_overwrite_0 {
        actions = {
            overwrite_1();
        }
        const default_action = overwrite_1();
    }
    apply {
        tbl_overwrite.apply();
        switch (t_0.apply().action_run) {
            setTag: {
                tbl_overwrite_0.apply();
            }
            default: {
            }
        }
    }
}

control Pipe(in bit<8> k, out bit<8> tag);
package Top(Pipe c);
Top(C()) main;
