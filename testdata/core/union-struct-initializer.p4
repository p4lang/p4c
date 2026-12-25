// SPDX-FileCopyrightText: 2026 anishan
// SPDX-License-Identifier: Apache-2.0
header H {
    bit<8> x;
}

header_union U {
    H a;
    H b;
}

struct S {
    bit<8> n;
    U u;
}

// Keep the call through the midend so NestedStructs rebuilds the argument.
extern bit<8> get(in S s);

control C(out bit<8> y) {
    apply {
        S s;
        s.n = 8w3;
        s.u.a = { 8w1 };
        y = get(s);
    }
}

control I(out bit<8> y);
package Top(I c);
Top(C()) main;
