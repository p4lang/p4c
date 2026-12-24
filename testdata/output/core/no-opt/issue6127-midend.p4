header Cell {
    bit<8> value;
}

control Check(in bit<8> x, in bit<8> y, out bool first, out bool second) {
    Cell choice_0_f0;
    Cell choice_0_f1;
    @hidden action issue6127l17() {
        choice_0_f0.setValid();
        choice_0_f0.value = x;
        choice_0_f1.setValid();
        choice_0_f0.setInvalid();
        choice_0_f1.value = y;
        first = choice_0_f0.isValid();
        second = choice_0_f1.isValid();
    }
    @hidden table tbl_issue6127l17 {
        actions = {
            issue6127l17();
        }
        const default_action = issue6127l17();
    }
    apply {
        tbl_issue6127l17.apply();
    }
}

control C(in bit<8> x, in bit<8> y, out bool first, out bool second);
package Top(C c);
Top(Check()) main;
