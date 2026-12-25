#include <core.p4>

action flip(inout bool b) {
    b = !b;
}
control I(out bool result);
package Top(I c);
control Example(out bool result) {
    bool flag = false;
    table t {
        actions = {
            flip(flag);
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        t.apply();
        result = flag;
    }
}

Top(Example()) main;
