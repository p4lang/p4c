// SPDX-FileCopyrightText: 2026 Anant Kumar
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

typedef error Err_t;

struct S {
    Err_t e;
    bit<8> b;
}

const error E1 = error.NoMatch;
const Err_t E2 = Err_t.StackOutOfBounds;
const S S1 = { error.PacketTooShort, 1 };

control C(inout bit<8> x, out error e) {
    apply {
        const error local = error.HeaderTooShort;
        if (E1 == error.NoMatch && S1.e == error.PacketTooShort) {
            x = S1.b;
        }
        e = x == 1 ? E2 : local;
    }
}

control Ctrl(inout bit<8> x, out error e);
package Top(Ctrl c);
Top(C()) main;
