/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control C(inout bit<0> b);
package P(C c);

control CImpl(inout bit<0> b) {
    apply {
        b = 4w2[4+:0];
    }
}

P(CImpl()) main;
