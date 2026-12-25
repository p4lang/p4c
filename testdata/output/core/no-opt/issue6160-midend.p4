#include <core.p4>

bool enabled() {
    return true;
}
control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    @name("Write.b") bool b;
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
    }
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
