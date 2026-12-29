#include <core.p4>

@command_line("--preferSwitch") control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    action toggle() {
        y = !y;
    }
    table a {
        actions = {
            toggle();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table b {
        actions = {
            toggle();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        switch (a.apply().action_run) {
            toggle: {
                y = true;
            }
            default: {
            }
        }
        switch (b.apply().action_run) {
            toggle: {
                y = false;
            }
            default: {
            }
        }
    }
}

Top(Write()) main;
