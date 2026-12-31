#include <core.p4>

control C(in bit<8> k, out bit<8> tag) {
    action setTag() {
        tag = 8w117;
    }
    action overwrite() {
        tag = 8w202;
    }
    action other() {
    }
    table t {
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
        switch (t.apply().action_run) {
            setTag: {
                overwrite();
            }
            default: {
            }
        }
    }
}

control Pipe(in bit<8> k, out bit<8> tag);
package Top(Pipe c);
Top(C()) main;
