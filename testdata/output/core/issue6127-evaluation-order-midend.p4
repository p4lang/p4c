header H {
    bit<8> value;
}

struct S {
    H    h;
    H    other;
    bool seen;
}

struct Row {
    H[2] cells;
}

control Check(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult) {
    H tmp_h;
    H tmp_other;
    bool tmp_seen;
    H s_0_h;
    H s_0_other;
    H named_0_h;
    H named_0_other;
    H t_0_h;
    H t_0_other;
    @name("Check.hs") H[2] hs_0;
    @name("Check.grid") Row[2] grid_0;
    H choice_0_f0;
    H choice_0_f1;
    @name("Check.src") H src_0;
    @name("Check.dst") H dst_0;
    @name("Check.tmp") H tmp_2;
    @name("Check.tmp_0") H tmp_3;
    @name("Check.tmp_3") bit<32> tmp_6;
    @name("Check.tmp_6") bit<32> tmp_9;
    @name("Check.tmp_7") bit<32> tmp_21;
    @name("Check.h_0") H h_3;
    @name("Check.h_1") H h_4;
    @name("Check.h_2") H h_5;
    @hidden action issue6127evaluationorder47() {
        tmp_6 = 32w0;
    }
    @hidden action issue6127evaluationorder47_0() {
        tmp_6 = 32w1;
    }
    @hidden action issue6127evaluationorder10() {
        s_0_h.setInvalid();
        tmp_h.value = x;
        tmp_other.value = x;
        tmp_seen = s_0_h.isValid();
        s_0_h = tmp_h;
        s_0_other = tmp_other;
        s_0_h.setValid();
        s_0_other.setValid();
        oldRead = tmp_seen;
        nested0 = s_0_h.isValid();
        nested1 = s_0_other.isValid();
        named_0_h.setValid();
        named_0_other.setValid();
        named0 = named_0_h.isValid();
        named1 = named_0_other.isValid();
        t_0_h.setValid();
        tmp_2.value = x;
        tmp_2.setValid();
        tmp_3.value = x;
        tmp_3.setValid();
        h_3.setInvalid();
        t_0_h = tmp_2;
        t_0_other = tmp_3;
        sideEffectRead = h_3.isValid();
        hs_0[1].setInvalid();
        hs_0[0].setValid();
    }
    @hidden action issue6127evaluationorder47_1() {
        hs_0[32w0].setValid();
    }
    @hidden action issue6127evaluationorder47_2() {
        hs_0[32w1].setValid();
    }
    @hidden action issue6127evaluationorder15() {
    }
    @hidden action issue6127evaluationorder54() {
        tmp_9 = 32w0;
    }
    @hidden action issue6127evaluationorder54_0() {
        tmp_9 = 32w1;
    }
    @hidden action issue6127evaluationorder48() {
        stack0 = hs_0[0].isValid();
        stack1 = hs_0[1].isValid();
        grid_0[1].cells[1].setInvalid();
        grid_0[0].cells[0].setValid();
    }
    @hidden action issue6127evaluationorder54_1() {
        tmp_21 = 32w0;
    }
    @hidden action issue6127evaluationorder54_2() {
        tmp_21 = 32w1;
    }
    @hidden action issue6127evaluationorder54_3() {
        grid_0[32w0].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder54_4() {
        grid_0[32w0].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder54_5() {
        grid_0[32w1].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder54_6() {
        grid_0[32w1].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder15_0() {
    }
    @hidden action issue6127evaluationorder55() {
        nestedStackValid = grid_0[0].cells[0].isValid();
        nestedStackOther = grid_0[1].cells[1].isValid();
        choice_0_f0.setValid();
        choice_0_f1.setValid();
        choice_0_f0.setInvalid();
        union0 = choice_0_f0.isValid();
        union1 = choice_0_f1.isValid();
        src_0.setInvalid();
        dst_0.setInvalid();
        src_0.setInvalid();
        dst_0 = src_0;
        copiedValid = dst_0.isValid();
        plainResult = x ^ 8w1;
    }
    @hidden table tbl_issue6127evaluationorder10 {
        actions = {
            issue6127evaluationorder10();
        }
        const default_action = issue6127evaluationorder10();
    }
    @hidden table tbl_issue6127evaluationorder47 {
        actions = {
            issue6127evaluationorder47();
        }
        const default_action = issue6127evaluationorder47();
    }
    @hidden table tbl_issue6127evaluationorder47_0 {
        actions = {
            issue6127evaluationorder47_0();
        }
        const default_action = issue6127evaluationorder47_0();
    }
    @hidden table tbl_issue6127evaluationorder15 {
        actions = {
            issue6127evaluationorder15();
        }
        const default_action = issue6127evaluationorder15();
    }
    @hidden table tbl_issue6127evaluationorder47_1 {
        actions = {
            issue6127evaluationorder47_1();
        }
        const default_action = issue6127evaluationorder47_1();
    }
    @hidden table tbl_issue6127evaluationorder47_2 {
        actions = {
            issue6127evaluationorder47_2();
        }
        const default_action = issue6127evaluationorder47_2();
    }
    @hidden table tbl_issue6127evaluationorder48 {
        actions = {
            issue6127evaluationorder48();
        }
        const default_action = issue6127evaluationorder48();
    }
    @hidden table tbl_issue6127evaluationorder54 {
        actions = {
            issue6127evaluationorder54();
        }
        const default_action = issue6127evaluationorder54();
    }
    @hidden table tbl_issue6127evaluationorder54_0 {
        actions = {
            issue6127evaluationorder54_0();
        }
        const default_action = issue6127evaluationorder54_0();
    }
    @hidden table tbl_issue6127evaluationorder54_1 {
        actions = {
            issue6127evaluationorder54_1();
        }
        const default_action = issue6127evaluationorder54_1();
    }
    @hidden table tbl_issue6127evaluationorder54_2 {
        actions = {
            issue6127evaluationorder54_2();
        }
        const default_action = issue6127evaluationorder54_2();
    }
    @hidden table tbl_issue6127evaluationorder15_0 {
        actions = {
            issue6127evaluationorder15_0();
        }
        const default_action = issue6127evaluationorder15_0();
    }
    @hidden table tbl_issue6127evaluationorder54_3 {
        actions = {
            issue6127evaluationorder54_3();
        }
        const default_action = issue6127evaluationorder54_3();
    }
    @hidden table tbl_issue6127evaluationorder54_4 {
        actions = {
            issue6127evaluationorder54_4();
        }
        const default_action = issue6127evaluationorder54_4();
    }
    @hidden table tbl_issue6127evaluationorder54_5 {
        actions = {
            issue6127evaluationorder54_5();
        }
        const default_action = issue6127evaluationorder54_5();
    }
    @hidden table tbl_issue6127evaluationorder54_6 {
        actions = {
            issue6127evaluationorder54_6();
        }
        const default_action = issue6127evaluationorder54_6();
    }
    @hidden table tbl_issue6127evaluationorder55 {
        actions = {
            issue6127evaluationorder55();
        }
        const default_action = issue6127evaluationorder55();
    }
    apply {
        tbl_issue6127evaluationorder10.apply();
        if (hs_0[0].isValid()) {
            tbl_issue6127evaluationorder47.apply();
        } else {
            tbl_issue6127evaluationorder47_0.apply();
        }
        tbl_issue6127evaluationorder15.apply();
        if (tmp_6 == 32w0) {
            tbl_issue6127evaluationorder47_1.apply();
        } else if (tmp_6 == 32w1) {
            tbl_issue6127evaluationorder47_2.apply();
        }
        tbl_issue6127evaluationorder48.apply();
        if (grid_0[0].cells[0].isValid()) {
            tbl_issue6127evaluationorder54.apply();
        } else {
            tbl_issue6127evaluationorder54_0.apply();
        }
        if (grid_0[0].cells[0].isValid()) {
            tbl_issue6127evaluationorder54_1.apply();
        } else {
            tbl_issue6127evaluationorder54_2.apply();
        }
        tbl_issue6127evaluationorder15_0.apply();
        if (tmp_9 == 32w0) {
            if (tmp_21 == 32w0) {
                tbl_issue6127evaluationorder54_3.apply();
            } else if (tmp_21 == 32w1) {
                tbl_issue6127evaluationorder54_4.apply();
            }
        } else if (tmp_9 == 32w1) {
            if (tmp_21 == 32w0) {
                tbl_issue6127evaluationorder54_5.apply();
            } else if (tmp_21 == 32w1) {
                tbl_issue6127evaluationorder54_6.apply();
            }
        }
        tbl_issue6127evaluationorder55.apply();
    }
}

control C(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult);
package Top(C c);
Top(Check()) main;
