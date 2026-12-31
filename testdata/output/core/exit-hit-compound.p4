match_kind {
    exact
}

control Policy(in bit<2> op, in bool stop, out bit<1> flag) {
    action check() {
        if (stop) {
            exit;
        }
    }
    table acl {
        key = {
            op: exact;
        }
        actions = {
            check;
        }
        const entries = {
                        1 : check();
                        2 : check();
                        3 : check();
        }
        const default_action = check();
    }
    apply {
        flag = 1;
        if (op == 0) {
            flag &= (bit<1>)acl.apply().hit;
        } else if (op == 1) {
            flag = 0;
            flag |= (bit<1>)acl.apply().hit;
        } else {
            flag ^= (bit<1>)acl.apply().hit;
        }
    }
}

control Pipeline(in bit<2> op, in bool stop, out bit<1> flag);
package Top(Pipeline policy);
Top(Policy()) main;
