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

bool clearAndRead(inout H h) {
    bool hasReturned = false;
    bool retval;
    h.setInvalid();
    {
        hasReturned = true;
        retval = h.isValid();
    }
    return retval;
}
bit<8> invalidateAndReturn(inout H h, in bit<8> x) {
    bool hasReturned_0 = false;
    bit<8> retval_0;
    h.setInvalid();
    {
        hasReturned_0 = true;
        retval_0 = x;
    }
    return retval_0;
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
    H tmp;
    H tmp_0;
    bool tmp_1;
    bool tmp_2;
    bit<32> tmp_3;
    bit<8> tmp_4;
    bit<8> tmp_5;
    bit<32> tmp_6;
    bit<32> tmp_7;
    bit<8> tmp_8;
    bit<8> tmp_9;
    bit<32> tmp_10;
    bit<32> tmp_11;
    bit<32> tmp_12;
    apply {
        s_0.h.setInvalid();
        s_0.other.setInvalid();
        s_0.h.setInvalid();
        s_0.other.setInvalid();
        {
            s_0 = (S){h = (H){value = x},other = (H){value = x},seen = s_0.h.isValid()};
            s_0.h.setValid();
            s_0.other.setValid();
        }
        oldRead = s_0.seen;
        nested0 = s_0.h.isValid();
        nested1 = s_0.other.isValid();
        named_0.h.setInvalid();
        named_0.other.setInvalid();
        {
            named_0 = (S){h = (H){value = x},other = (H){value = x},seen = false};
            named_0.h.setValid();
            named_0.other.setValid();
        }
        named0 = named_0.h.isValid();
        named1 = named_0.other.isValid();
        t_0.h.setInvalid();
        t_0.other.setInvalid();
        t_0.h.setValid();
        t_0.h.value = 8w0;
        t_0.other.setInvalid();
        {
            tmp = (H){value = x};
            tmp.setValid();
        }
        {
            tmp_0 = (H){value = x};
            tmp_0.setValid();
        }
        tmp_2 = clearAndRead(t_0.h);
        tmp_1 = tmp_2;
        t_0 = (S){h = tmp,other = tmp_0,seen = tmp_1};
        sideEffectRead = t_0.seen;
        hs_0[0].setInvalid();
        hs_0[1].setInvalid();
        hs_0[0].setValid();
        hs_0[0].value = 8w0;
        if (hs_0[0].isValid()) {
            tmp_3 = 32w0;
        } else {
            tmp_3 = 32w1;
        }
        tmp_5 = invalidateAndReturn(hs_0[0], x);
        tmp_4 = tmp_5;
        {
            tmp_10 = tmp_3;
            hs_0[tmp_10] = (H){value = tmp_4};
            hs_0[tmp_10].setValid();
        }
        stack0 = hs_0[0].isValid();
        stack1 = hs_0[1].isValid();
        grid_0[0].cells[0].setInvalid();
        grid_0[0].cells[1].setInvalid();
        grid_0[1].cells[0].setInvalid();
        grid_0[1].cells[1].setInvalid();
        grid_0[0].cells[0].setValid();
        grid_0[0].cells[0].value = 8w0;
        if (grid_0[0].cells[0].isValid()) {
            tmp_6 = 32w0;
        } else {
            tmp_6 = 32w1;
        }
        if (grid_0[0].cells[0].isValid()) {
            tmp_7 = 32w0;
        } else {
            tmp_7 = 32w1;
        }
        tmp_9 = invalidateAndReturn(grid_0[0].cells[0], x);
        tmp_8 = tmp_9;
        {
            tmp_11 = tmp_6;
            tmp_12 = tmp_7;
            grid_0[tmp_11].cells[tmp_12] = (H){value = tmp_8};
            grid_0[tmp_11].cells[tmp_12].setValid();
        }
        nestedStackValid = grid_0[0].cells[0].isValid();
        nestedStackOther = grid_0[1].cells[1].isValid();
        choice_0.f0.setInvalid();
        choice_0.f1.setInvalid();
        {
            choice_0.f0 = (H){value = 8w13};
            choice_0.f0.setValid();
        }
        {
            choice_0.f1 = (H){value = x};
            choice_0.f1.setValid();
        }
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
