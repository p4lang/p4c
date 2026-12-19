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

control C(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s);
package P(C c);

control CImpl(inout bit<4> hi, inout bit<4> lo, inout bit<2> mid, inout bit<4> s) {
    apply {
        hi = E.A[7:4];
        lo = E.A[0+:4];
        mid = E.A[5:4];
        s = S.B[3:0];
    }
}

P(CImpl()) main;
