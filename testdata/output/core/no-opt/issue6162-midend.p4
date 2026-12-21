#include <core.p4>

control I(inout bool y);
package Top(I c);
control Write(inout bool y) {
    @name(".stop") action stop() {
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
    @hidden action issue6162l19() {
        y = true;
    }
    @hidden action issue6162l19_0() {
        y = false;
    }
    @hidden table tbl_issue6162l19 {
        actions = {
            issue6162l19();
        }
        const default_action = issue6162l19();
    }
    @hidden table tbl_issue6162l19_0 {
        actions = {
            issue6162l19_0();
        }
        const default_action = issue6162l19_0();
    }
    apply {
        if (t.apply().hit) {
            tbl_issue6162l19.apply();
        } else {
            tbl_issue6162l19_0.apply();
        }
    }
}

Top(Write()) main;
