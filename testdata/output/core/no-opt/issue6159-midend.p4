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
    @hidden action issue6159l12() {
        flag = false;
    }
    @hidden action issue6159l14() {
        result = flag;
    }
    @hidden table tbl_issue6159l12 {
        actions = {
            issue6159l12();
        }
        const default_action = issue6159l12();
    }
    @hidden table tbl_issue6159l14 {
        actions = {
            issue6159l14();
        }
        const default_action = issue6159l14();
    }
    apply {
        tbl_issue6159l12.apply();
        t.apply();
        tbl_issue6159l14.apply();
    }
}

Top(Example()) main;
