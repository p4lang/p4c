/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

enum bit<8> E {
    A = 8w0xa5
}

enum int<4> S {
    B = -3
}

control C(inout bit<4> hi, inout bit<4> plus, inout bit<4> s,
          inout bit<4> neg, inout bit<4> negplus);
package P(C c);

control CImpl(inout bit<4> hi, inout bit<4> plus, inout bit<4> s,
              inout bit<4> neg, inout bit<4> negplus) {
    apply {
        hi = E.A[11:8];
        plus = E.A[8+:4];
        s = S.B[4:1];
        neg = E.A[3:-1];
        negplus = E.A[-1+:4];
    }
}

P(CImpl()) main;
