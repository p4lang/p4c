#include <core.p4>

control I(out bool result);
package Top(I c);
control Example(out bool result) {
    @name("Example.flag") bool flag;
    @name("Example.b") bool b;
    @name(".flip") action flip() {
        b = flag;
        b = !b;
        flag = b;
    }
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
    }
    @name("Example.t") table t {
        actions = {
            flip();
            @defaultonly NoAction_0();
        }
        default_action = NoAction_0();
    }
    apply {
        flag = false;
        t.apply();
        result = flag;
    }
}

Top(Example()) main;
