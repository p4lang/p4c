control C(inout bit<8> x) {
    bool hasExited;
    @hidden action issue61191l10() {
        hasExited = true;
    }
    @hidden action issue61191l12() {
        x = 8w1;
    }
    @hidden action act() {
        hasExited = false;
    }
    @hidden action issue61191l10_0() {
        hasExited = true;
    }
    @hidden action issue61191l12_0() {
        x = 8w1;
    }
    @hidden table tbl_act {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_issue61191l10 {
        actions = {
            issue61191l10();
        }
        const default_action = issue61191l10();
    }
    @hidden table tbl_issue61191l12 {
        actions = {
            issue61191l12();
        }
        const default_action = issue61191l12();
    }
    @hidden table tbl_issue61191l10_0 {
        actions = {
            issue61191l10_0();
        }
        const default_action = issue61191l10_0();
    }
    @hidden table tbl_issue61191l12_0 {
        actions = {
            issue61191l12_0();
        }
        const default_action = issue61191l12_0();
    }
    apply {
        tbl_act.apply();
        if (x == 8w0) {
            tbl_issue61191l10.apply();
        } else {
            tbl_issue61191l12.apply();
        }
        if (hasExited) {
            ;
        } else if (x == 8w0) {
            tbl_issue61191l10_0.apply();
        } else {
            tbl_issue61191l12_0.apply();
        }
    }
}

control Entry(inout bit<8> x);
package Top(Entry c);
Top(C()) main;
