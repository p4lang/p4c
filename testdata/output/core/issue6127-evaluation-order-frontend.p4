header H {
    bit<8> value;
}

header_union Choice {
    H f0;
    H f1;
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
    @name("Check.s") S s_0;
    @name("Check.named") S named_0;
    @name("Check.t") S t_0;
    @name("Check.hs") H[2] hs_0;
    @name("Check.grid") Row[2] grid_0;
    @name("Check.choice") Choice choice_0;
    @name("Check.src") H src_0;
    @name("Check.dst") H dst_0;
    @name("Check.plain") bit<8> plain_0;
    @name("Check.tmp") H tmp_2;
    @name("Check.tmp_0") H tmp_3;
    @name("Check.tmp_1") bool tmp_4;
    @name("Check.tmp_2") bool tmp_5;
    @name("Check.tmp_3") bit<32> tmp_6;
    @name("Check.tmp_6") bit<32> tmp_9;
    @name("Check.tmp_7") bit<32> tmp_21;
    @name("Check.tmp") bit<32> tmp_24;
    @name("Check.tmp_0") bit<32> tmp_25;
    @name("Check.tmp_1") bit<32> tmp_26;
    @name("Check.h_0") H h_3;
    @name("Check.retval") bool retval;
    @name("Check.inlinedRetval") bool inlinedRetval_2;
    @name("Check.h_1") H h_4;
    @name("Check.h_2") H h_5;
    apply {
        s_0.h.setInvalid();
        s_0.other.setInvalid();
        s_0.h.setInvalid();
        s_0.other.setInvalid();
        s_0 = (S){h = (H){value = x},other = (H){value = x},seen = s_0.h.isValid()};
        s_0.h.setValid();
        s_0.other.setValid();
        oldRead = s_0.seen;
        nested0 = s_0.h.isValid();
        nested1 = s_0.other.isValid();
        named_0.h.setInvalid();
        named_0.other.setInvalid();
        named_0.h.setValid();
        named_0.other.setValid();
        named0 = named_0.h.isValid();
        named1 = named_0.other.isValid();
        t_0.h.setInvalid();
        t_0.other.setInvalid();
        t_0.h.setValid();
        t_0.other.setInvalid();
        tmp_2 = (H){value = x};
        tmp_2.setValid();
        tmp_3 = (H){value = x};
        tmp_3.setValid();
        h_3.setInvalid();
        retval = h_3.isValid();
        inlinedRetval_2 = retval;
        tmp_5 = inlinedRetval_2;
        tmp_4 = tmp_5;
        t_0 = (S){h = tmp_2,other = tmp_3,seen = tmp_4};
        sideEffectRead = t_0.seen;
        hs_0[0].setInvalid();
        hs_0[1].setInvalid();
        hs_0[0].setValid();
        if (hs_0[0].isValid()) {
            tmp_6 = 32w0;
        } else {
            tmp_6 = 32w1;
        }
        h_4.setInvalid();
        tmp_24 = tmp_6;
        hs_0[tmp_24].setValid();
        stack0 = hs_0[0].isValid();
        stack1 = hs_0[1].isValid();
        grid_0[0].cells[0].setInvalid();
        grid_0[0].cells[1].setInvalid();
        grid_0[1].cells[0].setInvalid();
        grid_0[1].cells[1].setInvalid();
        grid_0[0].cells[0].setValid();
        if (grid_0[0].cells[0].isValid()) {
            tmp_9 = 32w0;
        } else {
            tmp_9 = 32w1;
        }
        if (grid_0[0].cells[0].isValid()) {
            tmp_21 = 32w0;
        } else {
            tmp_21 = 32w1;
        }
        h_5.setInvalid();
        tmp_25 = tmp_9;
        tmp_26 = tmp_21;
        grid_0[tmp_25].cells[tmp_26].setValid();
        nestedStackValid = grid_0[0].cells[0].isValid();
        nestedStackOther = grid_0[1].cells[1].isValid();
        choice_0.f0.setInvalid();
        choice_0.f1.setInvalid();
        choice_0.f0.setValid();
        choice_0.f1.setValid();
        union0 = choice_0.f0.isValid();
        union1 = choice_0.f1.isValid();
        src_0.setInvalid();
        dst_0.setInvalid();
        src_0.setInvalid();
        dst_0 = src_0;
        copiedValid = dst_0.isValid();
        plain_0 = x;
        plain_0 = plain_0 ^ 8w1;
        plainResult = plain_0;
    }
}

control C(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult);
package Top(C c);
Top(Check()) main;
