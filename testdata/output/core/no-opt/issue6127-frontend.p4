header Cell {
    bit<8> value;
}

header_union Choice {
    Cell f0;
    Cell f1;
}

control Check(in bit<8> x, in bit<8> y, out bool first, out bool second) {
    @name("Check.choice") Choice choice_0;
    apply {
        choice_0.f0.setInvalid();
        choice_0.f1.setInvalid();
        {
            choice_0.f0 = (Cell){value = x};
            choice_0.f0.setValid();
        }
        {
            choice_0.f1 = (Cell){value = y};
            choice_0.f1.setValid();
        }
        first = choice_0.f0.isValid();
        second = choice_0.f1.isValid();
    }
}

control C(in bit<8> x, in bit<8> y, out bool first, out bool second);
package Top(C c);
Top(Check()) main;
