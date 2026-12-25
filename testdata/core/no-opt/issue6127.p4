// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

header Cell {
    bit<8> value;
}

header_union Choice {
    Cell f0;
    Cell f1;
}

control Check(
    in bit<8> x,
    in bit<8> y,
    out bool first,
    out bool second
) {
    apply {
        Choice choice;
        choice.f0 = { x };
        choice.f1 = { y };
        first = choice.f0.isValid();
        second = choice.f1.isValid();
    }
}

control C(
    in bit<8> x,
    in bit<8> y,
    out bool first,
    out bool second
);
package Top(C c);
Top(Check()) main;
