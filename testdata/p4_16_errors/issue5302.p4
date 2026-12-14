/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

const bool tmp = ((1) != (4w2[7:0]));

control C(inout bool b);
package P(C c);

control CImpl(inout bool b) {
    apply {
        b = tmp;
    }
}

P(CImpl()) main;
