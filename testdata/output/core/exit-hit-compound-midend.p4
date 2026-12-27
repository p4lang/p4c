match_kind {
    exact
}

control Policy(in bit<2> op, in bool stop, out bit<1> flag) {
    bool hasExited;
    @name("Policy.tmp") bool tmp;
    @name("Policy.tmp_0") bool tmp_0;
    @name("Policy.tmp_1") bool tmp_1;
    @name("Policy.check") action check() {
        if (stop) {
            hasExited = true;
        }
    }
    @name("Policy.acl") table acl_0 {
        key = {
            op: exact @name("op");
        }
        actions = {
            check();
        }
        const entries = {
                        2w1 : check();
                        2w2 : check();
                        2w3 : check();
        }
        const default_action = check();
    }
    @hidden action exithitcompound31() {
        tmp = true;
    }
    @hidden action exithitcompound31_0() {
        tmp = false;
    }
    @hidden action exithitcompound31_1() {
        flag = (bit<1>)tmp;
    }
    @hidden action exithitcompound34() {
        tmp_0 = true;
    }
    @hidden action exithitcompound34_0() {
        tmp_0 = false;
    }
    @hidden action exithitcompound33() {
        flag = 1w0;
    }
    @hidden action exithitcompound34_1() {
        flag = (bit<1>)tmp_0;
    }
    @hidden action exithitcompound36() {
        tmp_1 = true;
    }
    @hidden action exithitcompound36_0() {
        tmp_1 = false;
    }
    @hidden action exithitcompound36_1() {
        flag = (bit<1>)tmp_1 ^ 1w1;
    }
    @hidden action exithitcompound29() {
        hasExited = false;
        flag = 1w1;
    }
    @hidden table tbl_exithitcompound29 {
        actions = {
            exithitcompound29();
        }
        const default_action = exithitcompound29();
    }
    @hidden table tbl_exithitcompound31 {
        actions = {
            exithitcompound31();
        }
        const default_action = exithitcompound31();
    }
    @hidden table tbl_exithitcompound31_0 {
        actions = {
            exithitcompound31_0();
        }
        const default_action = exithitcompound31_0();
    }
    @hidden table tbl_exithitcompound31_1 {
        actions = {
            exithitcompound31_1();
        }
        const default_action = exithitcompound31_1();
    }
    @hidden table tbl_exithitcompound33 {
        actions = {
            exithitcompound33();
        }
        const default_action = exithitcompound33();
    }
    @hidden table tbl_exithitcompound34 {
        actions = {
            exithitcompound34();
        }
        const default_action = exithitcompound34();
    }
    @hidden table tbl_exithitcompound34_0 {
        actions = {
            exithitcompound34_0();
        }
        const default_action = exithitcompound34_0();
    }
    @hidden table tbl_exithitcompound34_1 {
        actions = {
            exithitcompound34_1();
        }
        const default_action = exithitcompound34_1();
    }
    @hidden table tbl_exithitcompound36 {
        actions = {
            exithitcompound36();
        }
        const default_action = exithitcompound36();
    }
    @hidden table tbl_exithitcompound36_0 {
        actions = {
            exithitcompound36_0();
        }
        const default_action = exithitcompound36_0();
    }
    @hidden table tbl_exithitcompound36_1 {
        actions = {
            exithitcompound36_1();
        }
        const default_action = exithitcompound36_1();
    }
    apply {
        tbl_exithitcompound29.apply();
        if (op == 2w0) {
            if (acl_0.apply().hit) {
                if (hasExited) {
                    ;
                } else {
                    tbl_exithitcompound31.apply();
                }
            } else if (hasExited) {
                ;
            } else {
                tbl_exithitcompound31_0.apply();
            }
            if (hasExited) {
                ;
            } else {
                tbl_exithitcompound31_1.apply();
            }
        } else if (op == 2w1) {
            tbl_exithitcompound33.apply();
            if (acl_0.apply().hit) {
                if (hasExited) {
                    ;
                } else {
                    tbl_exithitcompound34.apply();
                }
            } else if (hasExited) {
                ;
            } else {
                tbl_exithitcompound34_0.apply();
            }
            if (hasExited) {
                ;
            } else {
                tbl_exithitcompound34_1.apply();
            }
        } else {
            if (acl_0.apply().hit) {
                if (hasExited) {
                    ;
                } else {
                    tbl_exithitcompound36.apply();
                }
            } else if (hasExited) {
                ;
            } else {
                tbl_exithitcompound36_0.apply();
            }
            if (hasExited) {
                ;
            } else {
                tbl_exithitcompound36_1.apply();
            }
        }
    }
}

control Pipeline(in bit<2> op, in bool stop, out bit<1> flag);
package Top(Pipeline policy);
Top(Policy()) main;
