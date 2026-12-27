control Policy(out bool blocked) {
    action deny() {
        blocked = true;
        exit;
    }
    table acl {
        actions = {
            deny();
        }
        const default_action = deny();
    }
    apply {
        blocked = acl.apply().hit;
    }
}

control Pipeline(out bool blocked);
package Top(Pipeline policy);
Top(Policy()) main;
