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
    h.setInvalid();
    return h.isValid();
}
bit<8> invalidateAndReturn(inout H h, in bit<8> x) {
    h.setInvalid();
    return x;
}
control Check(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult) {
    apply {
        S s;
        s.h.setInvalid();
        s.other.setInvalid();
        s = (S){h = (H){value = x},other = (H){value = x},seen = s.h.isValid()};
        oldRead = s.seen;
        nested0 = s.h.isValid();
        nested1 = s.other.isValid();
        S named;
        named = (S){h = (H){value = x},other = (H){value = x},seen = false};
        named0 = named.h.isValid();
        named1 = named.other.isValid();
        S t;
        t.h.setValid();
        t.h.value = 8w0;
        t.other.setInvalid();
        t = (S){h = (H){value = x},other = (H){value = x},seen = clearAndRead(t.h)};
        sideEffectRead = t.seen;
        H[2] hs;
        hs[0].setValid();
        hs[0].value = 8w0;
        hs[(hs[0].isValid() ? 32w0 : 32w1)] = (H){value = invalidateAndReturn(hs[0], x)};
        stack0 = hs[0].isValid();
        stack1 = hs[1].isValid();
        Row[2] grid;
        grid[0].cells[0].setValid();
        grid[0].cells[0].value = 8w0;
        grid[(grid[0].cells[0].isValid() ? 32w0 : 32w1)].cells[(grid[0].cells[0].isValid() ? 32w0 : 32w1)] = (H){value = invalidateAndReturn(grid[0].cells[0], x)};
        nestedStackValid = grid[0].cells[0].isValid();
        nestedStackOther = grid[1].cells[1].isValid();
        Choice choice;
        choice.f0 = (H){value = 8w13};
        choice.f1 = (H){value = x};
        union0 = choice.f0.isValid();
        union1 = choice.f1.isValid();
        H src;
        H dst;
        src.setInvalid();
        dst = (H){value = x};
        dst = src;
        copiedValid = dst.isValid();
        bit<8> plain = x;
        plain = plain ^ 8w1;
        plainResult = plain;
    }
}

control C(in bit<8> x, out bool oldRead, out bool sideEffectRead, out bool nested0, out bool nested1, out bool named0, out bool named1, out bool stack0, out bool stack1, out bool union0, out bool union1, out bool copiedValid, out bool nestedStackValid, out bool nestedStackOther, out bit<8> plainResult);
package Top(C c);
Top(Check()) main;
