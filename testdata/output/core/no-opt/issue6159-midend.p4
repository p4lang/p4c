#include <core.p4>

control I(out bool result);
package Top(I c);
control Example(out bool result) {
    @name("Example.flag") bool flag;
    @name(".flip") action flip() {
        flag = !flag;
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
    @hidden action issue6159l9() {
        flag = false;
    }
    @hidden action issue6159l11() {
        result = flag;
    }
    @hidden table tbl_issue6159l9 {
        actions = {
            issue6159l9();
        }
        const default_action = issue6159l9();
    }
    @hidden table tbl_issue6159l11 {
        actions = {
            issue6159l11();
        }
        const default_action = issue6159l11();
    }
    apply {
        tbl_issue6159l9.apply();
        t.apply();
        tbl_issue6159l11.apply();
    }
}

Top(Example()) main;
