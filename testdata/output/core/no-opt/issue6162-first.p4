#include <core.p4>

action stop() {
    exit;
}
control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    table t {
        actions = {
            stop();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        y = t.apply().hit;
    }
}

Top(Write()) main;
