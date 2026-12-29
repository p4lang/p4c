#include <core.p4>

bool enabled() {
    @name("hasReturned") bool hasReturned_0;
    @name("retval") bool retval_0;
    hasReturned_0 = false;
    {
        hasReturned_0 = true;
        retval_0 = true;
    }
    return retval_0;
}
control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
    }
    @name("Write.b") bool b;
    @name("Write.set") action set_0() {
        b = enabled();
        y = b;
    }
    @name("Write.t") table t {
        actions = {
            set_0();
            @defaultonly NoAction_0();
        }
        default_action = NoAction_0();
    }
    apply {
        t.apply();
    }
}

Top(Write()) main;
