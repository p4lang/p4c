/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

match_kind { exact }

control Policy(in bit<2> op, in bool stop, out bit<1> flag) {
    action check() {
        if (stop) {
            exit;
        }
    }

    table acl {
        key = { op : exact; }
        actions = { check; }
        const entries = {
            1 : check();
            2 : check();
            3 : check();
        }
        const default_action = check();
    }

    apply {
        // Each operation flips flag unless check exits before the write.
        flag = 1;
        if (op == 0) {
            flag &= (bit<1>)acl.apply().hit;  // miss
        } else if (op == 1) {
            flag = 0;
            flag |= (bit<1>)acl.apply().hit;  // hit
        } else {
            flag ^= (bit<1>)acl.apply().hit;  // hit
        }
    }
}

control Pipeline(in bit<2> op, in bool stop, out bit<1> flag);
package Top(Pipeline policy);
Top(Policy()) main;
