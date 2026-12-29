#include <core.p4>

control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    @name(".stop") action stop() {
        exit;
    }
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
    }
    @name("Write.t") table t {
        actions = {
            stop();
            @defaultonly NoAction_0();
        }
        default_action = NoAction_0();
    }
    apply {
        y = t.apply().hit;
    }
}

Top(Write()) main;
