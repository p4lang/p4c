control Policy(out bool blocked) {
    @name("Policy.deny") action deny() {
        blocked = true;
        exit;
    }
    @name("Policy.acl") table acl_0 {
        actions = {
            deny();
        }
        const default_action = deny();
    }
    apply {
        blocked = acl_0.apply().hit;
    }
}

control Pipeline(out bool blocked);
package Top(Pipeline policy);
Top(Policy()) main;
