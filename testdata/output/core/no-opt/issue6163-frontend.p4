#include <core.p4>

@command_line("--preferSwitch") control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
    }
    @name("Write.toggle") action toggle_0() {
        y = !y;
    }
    @name("Write.toggle") action toggle_2() {
        y = !y;
    }
    @name("Write.a") table a {
        actions = {
            toggle_0();
            @defaultonly NoAction_0();
        }
        default_action = NoAction_0();
    }
    @name("Write.b") table b {
        actions = {
            toggle_2();
            @defaultonly NoAction_3();
        }
        default_action = NoAction_3();
    }
    apply {
        switch (a.apply().action_run) {
            toggle_0: {
                y = true;
            }
            default: {
            }
        }
        switch (b.apply().action_run) {
            toggle_2: {
                y = false;
            }
            default: {
            }
        }
    }
}

Top(Write()) main;
