enum a_action_run_t {
    a_toggle,
    a_NoAction
}

enum b_action_run_t {
    b_toggle,
    b_NoAction
}
#include <core.p4>

@command_line("--preferSwitch") control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    a_action_run_t a_action_run;
    b_action_run_t b_action_run;
    @noWarn("unused") @name(".NoAction") action NoAction_0() {
        a_action_run = a_action_run_t.a_NoAction;
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
        b_action_run = b_action_run_t.b_NoAction;
    }
    @name("Write.toggle") action toggle_0() {
        a_action_run = a_action_run_t.a_toggle;
        y = !y;
    }
    @name("Write.toggle") action toggle_2() {
        b_action_run = b_action_run_t.b_toggle;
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
    @hidden action issue6163l13() {
        y = true;
    }
    @hidden action issue6163l14() {
        y = false;
    }
    @hidden table tbl_issue6163l13 {
        actions = {
            issue6163l13();
        }
        const default_action = issue6163l13();
    }
    @hidden table tbl_issue6163l14 {
        actions = {
            issue6163l14();
        }
        const default_action = issue6163l14();
    }
    apply {
        a.apply();
        switch (a_action_run) {
            a_action_run_t.a_toggle: {
                tbl_issue6163l13.apply();
            }
            default: {
            }
        }
        b.apply();
        switch (b_action_run) {
            b_action_run_t.b_toggle: {
                tbl_issue6163l14.apply();
            }
            default: {
            }
        }
    }
}

Top(Write()) main;
