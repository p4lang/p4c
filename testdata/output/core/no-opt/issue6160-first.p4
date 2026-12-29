#include <core.p4>

bool enabled() {
    return true;
}
control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    action set(in bool b) {
        y = b;
    }
    table t {
        actions = {
            set(enabled());
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        t.apply();
    }
}

Top(Write()) main;
