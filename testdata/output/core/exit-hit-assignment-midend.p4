control Policy(out bool blocked) {
    bool hasExited;
    @name("Policy.deny") action deny() {
        blocked = true;
        hasExited = true;
    }
    @name("Policy.acl") table acl_0 {
        actions = {
            deny();
        }
        const default_action = deny();
    }
    @hidden action exithitassignment17() {
        blocked = true;
    }
    @hidden action exithitassignment17_0() {
        blocked = false;
    }
    @hidden action act() {
        hasExited = false;
    }
    @hidden table tbl_act {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_exithitassignment17 {
        actions = {
            exithitassignment17();
        }
        const default_action = exithitassignment17();
    }
    @hidden table tbl_exithitassignment17_0 {
        actions = {
            exithitassignment17_0();
        }
        const default_action = exithitassignment17_0();
    }
    apply {
        tbl_act.apply();
        if (acl_0.apply().hit) {
            if (hasExited) {
                ;
            } else {
                tbl_exithitassignment17.apply();
            }
        } else if (hasExited) {
            ;
        } else {
            tbl_exithitassignment17_0.apply();
        }
    }
}

control Pipeline(out bool blocked);
package Top(Pipeline policy);
Top(Policy()) main;
