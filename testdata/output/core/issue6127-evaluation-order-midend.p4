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
    @hidden action issue6127evaluationorder44() {
        tmp_6 = 32w0;
    }
    @hidden action issue6127evaluationorder44_0() {
        tmp_6 = 32w1;
    }
    @hidden action issue6127evaluationorder7() {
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
    @hidden action issue6127evaluationorder44_1() {
        hs_0[32w0].setValid();
    }
    @hidden action issue6127evaluationorder44_2() {
        hs_0[32w1].setValid();
    }
    @hidden action issue6127evaluationorder12() {
    }
    @hidden action issue6127evaluationorder51() {
        tmp_9 = 32w0;
    }
    @hidden action issue6127evaluationorder51_0() {
        tmp_9 = 32w1;
    }
    @hidden action issue6127evaluationorder45() {
        stack0 = hs_0[0].isValid();
        stack1 = hs_0[1].isValid();
        grid_0[1].cells[1].setInvalid();
        grid_0[0].cells[0].setValid();
    }
    @hidden action issue6127evaluationorder51_1() {
        tmp_21 = 32w0;
    }
    @hidden action issue6127evaluationorder51_2() {
        tmp_21 = 32w1;
    }
    @hidden action issue6127evaluationorder51_3() {
        grid_0[32w0].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder51_4() {
        grid_0[32w0].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder51_5() {
        grid_0[32w1].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder51_6() {
        grid_0[32w1].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder12_0() {
    }
    @hidden action issue6127evaluationorder52() {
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
    @hidden table tbl_issue6127evaluationorder7 {
        actions = {
            issue6127evaluationorder7();
        }
        const default_action = issue6127evaluationorder7();
    }
    @hidden table tbl_issue6127evaluationorder44 {
        actions = {
            issue6127evaluationorder44();
        }
        const default_action = issue6127evaluationorder44();
    }
    @hidden table tbl_issue6127evaluationorder44_0 {
        actions = {
            issue6127evaluationorder44_0();
        }
        const default_action = issue6127evaluationorder44_0();
    }
    @hidden table tbl_issue6127evaluationorder12 {
        actions = {
            issue6127evaluationorder12();
        }
        const default_action = issue6127evaluationorder12();
    }
    @hidden table tbl_issue6127evaluationorder44_1 {
        actions = {
            issue6127evaluationorder44_1();
        }
        const default_action = issue6127evaluationorder44_1();
    }
    @hidden table tbl_issue6127evaluationorder44_2 {
        actions = {
            issue6127evaluationorder44_2();
        }
        const default_action = issue6127evaluationorder44_2();
    }
    @hidden table tbl_issue6127evaluationorder45 {
        actions = {
            issue6127evaluationorder45();
        }
        const default_action = issue6127evaluationorder45();
    }
    @hidden table tbl_issue6127evaluationorder51 {
        actions = {
            issue6127evaluationorder51();
        }
        const default_action = issue6127evaluationorder51();
    }
    @hidden table tbl_issue6127evaluationorder51_0 {
        actions = {
            issue6127evaluationorder51_0();
        }
        const default_action = issue6127evaluationorder51_0();
    }
    @hidden table tbl_issue6127evaluationorder51_1 {
        actions = {
            issue6127evaluationorder51_1();
        }
        const default_action = issue6127evaluationorder51_1();
    }
    @hidden table tbl_issue6127evaluationorder51_2 {
        actions = {
            issue6127evaluationorder51_2();
        }
        const default_action = issue6127evaluationorder51_2();
    }
    @hidden table tbl_issue6127evaluationorder12_0 {
        actions = {
            issue6127evaluationorder12_0();
        }
        const default_action = issue6127evaluationorder12_0();
    }
    @hidden table tbl_issue6127evaluationorder51_3 {
        actions = {
            issue6127evaluationorder51_3();
        }
        const default_action = issue6127evaluationorder51_3();
    }
    @hidden table tbl_issue6127evaluationorder51_4 {
        actions = {
            issue6127evaluationorder51_4();
        }
        const default_action = issue6127evaluationorder51_4();
    }
    @hidden table tbl_issue6127evaluationorder51_5 {
        actions = {
            issue6127evaluationorder51_5();
        }
        const default_action = issue6127evaluationorder51_5();
    }
    @hidden table tbl_issue6127evaluationorder51_6 {
        actions = {
            issue6127evaluationorder51_6();
        }
        const default_action = issue6127evaluationorder51_6();
    }
    @hidden table tbl_issue6127evaluationorder52 {
        actions = {
            issue6127evaluationorder52();
        }
        const default_action = issue6127evaluationorder52();
    }
    apply {
        tbl_issue6127evaluationorder7.apply();
        if (hs_0[0].isValid()) {
            tbl_issue6127evaluationorder44.apply();
        } else {
            tbl_issue6127evaluationorder44_0.apply();
        }
        tbl_issue6127evaluationorder12.apply();
        if (tmp_6 == 32w0) {
            tbl_issue6127evaluationorder44_1.apply();
        } else if (tmp_6 == 32w1) {
            tbl_issue6127evaluationorder44_2.apply();
        }
        tbl_issue6127evaluationorder45.apply();
        if (grid_0[0].cells[0].isValid()) {
            tbl_issue6127evaluationorder51.apply();
        } else {
            tbl_issue6127evaluationorder51_0.apply();
        }
        if (grid_0[0].cells[0].isValid()) {
            tbl_issue6127evaluationorder51_1.apply();
        } else {
            tbl_issue6127evaluationorder51_2.apply();
        }
        tbl_issue6127evaluationorder12_0.apply();
        if (tmp_9 == 32w0) {
            if (tmp_21 == 32w0) {
                tbl_issue6127evaluationorder51_3.apply();
            } else if (tmp_21 == 32w1) {
                tbl_issue6127evaluationorder51_4.apply();
            }
        } else if (tmp_9 == 32w1) {
            if (tmp_21 == 32w0) {
                tbl_issue6127evaluationorder51_5.apply();
            } else if (tmp_21 == 32w1) {
                tbl_issue6127evaluationorder51_6.apply();
            }
        }
        tbl_issue6127evaluationorder52.apply();
    }
}

control C(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult);
package Top(C c);
Top(Check()) main;
