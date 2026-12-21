#include <core.p4>

@command_line("--preferSwitch") control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    action toggle() {
        y = !y;
    }
    table a {
        actions = {
            toggle;
        }
    }
    table b {
        actions = {
            toggle;
        }
    }
    apply {
        switch (a.apply().action_run) {
            toggle: {
                y = true;
            }
        }
        switch (b.apply().action_run) {
            toggle: {
                y = false;
            }
        }
    }
}

Top(Write()) main;
