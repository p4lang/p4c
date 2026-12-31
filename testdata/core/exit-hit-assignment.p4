/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control Policy(out bool blocked) {
    action deny() {
        blocked = true;
        exit;
    }
    table acl {
        actions = { deny; }
        const default_action = deny();
    }
    apply {
        blocked = acl.apply().hit;
    }
}

control Pipeline(out bool blocked);
package Top(Pipeline policy);
Top(Policy()) main;
