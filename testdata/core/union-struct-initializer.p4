// SPDX-FileCopyrightText: 2026 anishan
// SPDX-License-Identifier: Apache-2.0
header H {
    bit<8> x;
}

header_union U {
    H a;
    H b;
}

struct Input {
    U choice;
}

struct S {
    bit<8> n;
    U u;
}

// Keep the call through the midend so NestedStructs rebuilds the argument.
extern bit<8> get(in S s);

control C(in U[2] st, in Input src,
          out bit<8> fromLocal, out bit<8> fromStack,
          out bit<8> fromMember, out bit<8> fromNested) {
    apply {
        S s;
        s.n = 8w3;
        s.u.a = { 8w1 };
        fromLocal = get(s);

        // The destination fields are flattened, but the stack parameter is retained.
        fromStack = get((S){ n = 8w1, u = st[0] });

        // The two structs use different names for their union fields.
        fromMember = get((S){ u = src.choice, n = 8w2 });

        // Visit the inner initializer as well as the access to its union field.
        fromNested = get((S){ n = 8w4, u = ((S){ n = 8w5, u = st[1] }).u });
    }
}

control I(in U[2] st, in Input src,
          out bit<8> fromLocal, out bit<8> fromStack,
          out bit<8> fromMember, out bit<8> fromNested);
package Top(I c);
Top(C()) main;
