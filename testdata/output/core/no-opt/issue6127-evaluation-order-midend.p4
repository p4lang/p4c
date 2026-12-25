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

bool clearAndRead(inout H h) {
    h.setInvalid();
    return h.isValid();
}
bit<8> invalidateAndReturn(inout H h, in bit<8> x) {
    h.setInvalid();
    return x;
}
control Check(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult) {
    H tmp_13_h;
    H tmp_13_other;
    bool tmp_13_seen;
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
    H tmp;
    H tmp_0;
    bool tmp_2;
    bit<32> tmp_3;
    bit<8> tmp_5;
    bit<32> tmp_6;
    bit<32> tmp_7;
    bit<8> tmp_9;
    @hidden action issue6127evaluationorder47() {
        tmp_3 = 32w0;
    }
    @hidden action issue6127evaluationorder47_0() {
        tmp_3 = 32w1;
    }
    @hidden action issue6127evaluationorder24() {
        s_0_h.setInvalid();
        tmp_13_h.value = x;
        tmp_13_other.value = x;
        tmp_13_seen = s_0_h.isValid();
        s_0_h = tmp_13_h;
        s_0_other = tmp_13_other;
        s_0_h.setValid();
        s_0_other.setValid();
        oldRead = tmp_13_seen;
        nested0 = s_0_h.isValid();
        nested1 = s_0_other.isValid();
        named_0_h.value = x;
        named_0_other.value = x;
        named_0_h.setValid();
        named_0_other.setValid();
        named0 = named_0_h.isValid();
        named1 = named_0_other.isValid();
        t_0_h.setInvalid();
        t_0_h.setValid();
        t_0_h.value = 8w0;
        tmp.value = x;
        tmp.setValid();
        tmp_0.value = x;
        tmp_0.setValid();
        tmp_2 = clearAndRead(t_0_h);
        t_0_h = tmp;
        t_0_other = tmp_0;
        sideEffectRead = tmp_2;
        hs_0[0].setInvalid();
        hs_0[1].setInvalid();
        hs_0[0].setValid();
        hs_0[0].value = 8w0;
    }
    @hidden action issue6127evaluationorder47_1() {
        hs_0[32w0].value = tmp_5;
    }
    @hidden action issue6127evaluationorder47_2() {
        hs_0[32w1].value = tmp_5;
    }
    @hidden action issue6127evaluationorder47_3() {
        tmp_5 = invalidateAndReturn(hs_0[0], x);
    }
    @hidden action issue6127evaluationorder47_4() {
        hs_0[32w0].setValid();
    }
    @hidden action issue6127evaluationorder47_5() {
        hs_0[32w1].setValid();
    }
    @hidden action issue6127evaluationorder54() {
        tmp_6 = 32w0;
    }
    @hidden action issue6127evaluationorder54_0() {
        tmp_6 = 32w1;
    }
    @hidden action issue6127evaluationorder48() {
        stack0 = hs_0[0].isValid();
        stack1 = hs_0[1].isValid();
        grid_0[0].cells[0].setInvalid();
        grid_0[0].cells[1].setInvalid();
        grid_0[1].cells[0].setInvalid();
        grid_0[1].cells[1].setInvalid();
        grid_0[0].cells[0].setValid();
        grid_0[0].cells[0].value = 8w0;
    }
    @hidden action issue6127evaluationorder54_1() {
        tmp_7 = 32w0;
    }
    @hidden action issue6127evaluationorder54_2() {
        tmp_7 = 32w1;
    }
    @hidden action issue6127evaluationorder54_3() {
        grid_0[32w0].cells[32w0].value = tmp_9;
    }
    @hidden action issue6127evaluationorder54_4() {
        grid_0[32w0].cells[32w1].value = tmp_9;
    }
    @hidden action issue6127evaluationorder54_5() {
        grid_0[32w1].cells[32w0].value = tmp_9;
    }
    @hidden action issue6127evaluationorder54_6() {
        grid_0[32w1].cells[32w1].value = tmp_9;
    }
    @hidden action issue6127evaluationorder54_7() {
        tmp_9 = invalidateAndReturn(grid_0[0].cells[0], x);
    }
    @hidden action issue6127evaluationorder54_8() {
        grid_0[32w0].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder54_9() {
        grid_0[32w0].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder54_10() {
        grid_0[32w1].cells[32w0].setValid();
    }
    @hidden action issue6127evaluationorder54_11() {
        grid_0[32w1].cells[32w1].setValid();
    }
    @hidden action issue6127evaluationorder55() {
        nestedStackValid = grid_0[0].cells[0].isValid();
        nestedStackOther = grid_0[1].cells[1].isValid();
        choice_0_f0.setValid();
        choice_0_f0.value = 8w13;
        choice_0_f0.setValid();
        choice_0_f1.value = x;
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
    @hidden table tbl_issue6127evaluationorder24 {
        actions = {
            issue6127evaluationorder24();
        }
        const default_action = issue6127evaluationorder24();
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
    @hidden table tbl_issue6127evaluationorder47_1 {
        actions = {
            issue6127evaluationorder47_3();
        }
        const default_action = issue6127evaluationorder47_3();
    }
    @hidden table tbl_issue6127evaluationorder47_2 {
        actions = {
            issue6127evaluationorder47_1();
        }
        const default_action = issue6127evaluationorder47_1();
    }
    @hidden table tbl_issue6127evaluationorder47_3 {
        actions = {
            issue6127evaluationorder47_2();
        }
        const default_action = issue6127evaluationorder47_2();
    }
    @hidden table tbl_issue6127evaluationorder47_4 {
        actions = {
            issue6127evaluationorder47_4();
        }
        const default_action = issue6127evaluationorder47_4();
    }
    @hidden table tbl_issue6127evaluationorder47_5 {
        actions = {
            issue6127evaluationorder47_5();
        }
        const default_action = issue6127evaluationorder47_5();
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
    @hidden table tbl_issue6127evaluationorder54_3 {
        actions = {
            issue6127evaluationorder54_7();
        }
        const default_action = issue6127evaluationorder54_7();
    }
    @hidden table tbl_issue6127evaluationorder54_4 {
        actions = {
            issue6127evaluationorder54_3();
        }
        const default_action = issue6127evaluationorder54_3();
    }
    @hidden table tbl_issue6127evaluationorder54_5 {
        actions = {
            issue6127evaluationorder54_4();
        }
        const default_action = issue6127evaluationorder54_4();
    }
    @hidden table tbl_issue6127evaluationorder54_6 {
        actions = {
            issue6127evaluationorder54_5();
        }
        const default_action = issue6127evaluationorder54_5();
    }
    @hidden table tbl_issue6127evaluationorder54_7 {
        actions = {
            issue6127evaluationorder54_6();
        }
        const default_action = issue6127evaluationorder54_6();
    }
    @hidden table tbl_issue6127evaluationorder54_8 {
        actions = {
            issue6127evaluationorder54_8();
        }
        const default_action = issue6127evaluationorder54_8();
    }
    @hidden table tbl_issue6127evaluationorder54_9 {
        actions = {
            issue6127evaluationorder54_9();
        }
        const default_action = issue6127evaluationorder54_9();
    }
    @hidden table tbl_issue6127evaluationorder54_10 {
        actions = {
            issue6127evaluationorder54_10();
        }
        const default_action = issue6127evaluationorder54_10();
    }
    @hidden table tbl_issue6127evaluationorder54_11 {
        actions = {
            issue6127evaluationorder54_11();
        }
        const default_action = issue6127evaluationorder54_11();
    }
    @hidden table tbl_issue6127evaluationorder55 {
        actions = {
            issue6127evaluationorder55();
        }
        const default_action = issue6127evaluationorder55();
    }
    apply {
        tbl_issue6127evaluationorder24.apply();
        if (hs_0[0].isValid()) {
            tbl_issue6127evaluationorder47.apply();
        } else {
            tbl_issue6127evaluationorder47_0.apply();
        }
        tbl_issue6127evaluationorder47_1.apply();
        if (tmp_3 == 32w0) {
            tbl_issue6127evaluationorder47_2.apply();
        } else if (tmp_3 == 32w1) {
            tbl_issue6127evaluationorder47_3.apply();
        }
        if (tmp_3 == 32w0) {
            tbl_issue6127evaluationorder47_4.apply();
        } else if (tmp_3 == 32w1) {
            tbl_issue6127evaluationorder47_5.apply();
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
        tbl_issue6127evaluationorder54_3.apply();
        if (tmp_6 == 32w0) {
            if (tmp_7 == 32w0) {
                tbl_issue6127evaluationorder54_4.apply();
            } else if (tmp_7 == 32w1) {
                tbl_issue6127evaluationorder54_5.apply();
            }
        } else if (tmp_6 == 32w1) {
            if (tmp_7 == 32w0) {
                tbl_issue6127evaluationorder54_6.apply();
            } else if (tmp_7 == 32w1) {
                tbl_issue6127evaluationorder54_7.apply();
            }
        }
        if (tmp_6 == 32w0) {
            if (tmp_7 == 32w0) {
                tbl_issue6127evaluationorder54_8.apply();
            } else if (tmp_7 == 32w1) {
                tbl_issue6127evaluationorder54_9.apply();
            }
        } else if (tmp_6 == 32w1) {
            if (tmp_7 == 32w0) {
                tbl_issue6127evaluationorder54_10.apply();
            } else if (tmp_7 == 32w1) {
                tbl_issue6127evaluationorder54_11.apply();
            }
        }
        tbl_issue6127evaluationorder55.apply();
    }
}

control C(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult);
package Top(C c);
Top(Check()) main;
