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
            flag &= (bit<1>)acl.apply().hit;
        } else if (op == 2w1) {
            flag = 1w0;
            flag |= (bit<1>)acl.apply().hit;
        } else {
            flag ^= (bit<1>)acl.apply().hit;
        }
    }
}

control Pipeline(in bit<2> op, in bool stop, out bit<1> flag);
package Top(Pipeline policy);
Top(Policy()) main;
