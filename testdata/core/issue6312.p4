// SPDX-FileCopyrightText: 2026 anishan
// SPDX-License-Identifier: Apache-2.0

T identity<T>(in T x) {
    return x;
}

action copy(in bit<8> x, out bit<8> y) {
    y = identity<bit<8>>(x);
}

control C(in bit<8> x, out bit<8> y) {
    apply {
        copy(x, y);
    }
}

control Proto(in bit<8> x, out bit<8> y);
package Top(Proto c);
Top(C()) main;
