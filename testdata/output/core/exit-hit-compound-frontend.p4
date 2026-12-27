match_kind {
    exact
}

control Policy(in bit<2> op, in bool stop, out bit<1> flag) {
    @name("Policy.tmp") bool tmp;
    @name("Policy.tmp_0") bool tmp_0;
    @name("Policy.tmp_1") bool tmp_1;
    @name("Policy.check") action check() {
        if (stop) {
            exit;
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
    apply {
        flag = 1w1;
        if (op == 2w0) {
            tmp = acl_0.apply().hit;
            flag = flag & (bit<1>)tmp;
        } else if (op == 2w1) {
            flag = 1w0;
            tmp_0 = acl_0.apply().hit;
            flag = flag | (bit<1>)tmp_0;
        } else {
            tmp_1 = acl_0.apply().hit;
            flag = flag ^ (bit<1>)tmp_1;
        }
    }
}

control Pipeline(in bit<2> op, in bool stop, out bit<1> flag);
package Top(Pipeline policy);
Top(Policy()) main;
