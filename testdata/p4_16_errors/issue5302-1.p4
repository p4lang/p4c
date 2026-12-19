/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control C(inout bit<4> b);
package P(C c);

control CImpl(inout bit<4> b) {
    apply {
        b = 4w2[6+:4];
    }
}

P(CImpl()) main;
