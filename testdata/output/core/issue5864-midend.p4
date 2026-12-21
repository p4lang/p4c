header H {
    bit<8> x;
}

header_union HU {
    H a;
    H b;
}

struct Headers {
    HU[1] stack;
}

control C(inout Headers h);
package Main(C c);
control c(inout Headers h) {
    @hidden action issue5864l26() {
        h.stack[0].a.x = 8w2;
    }
    @hidden action issue5864l29() {
        h.stack[0].a.x = 8w3;
    }
    @hidden table tbl_issue5864l26 {
        actions = {
            issue5864l26();
        }
        const default_action = issue5864l26();
    }
    @hidden table tbl_issue5864l29 {
        actions = {
            issue5864l29();
        }
        const default_action = issue5864l29();
    }
    apply {
        if (h.stack[0].a.isValid()) {
            tbl_issue5864l26.apply();
        }
        if (h.stack[0].b.isValid()) {
            tbl_issue5864l29.apply();
        }
    }
}

Main(c()) main;
