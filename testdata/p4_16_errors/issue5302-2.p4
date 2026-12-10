/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern void sink(in bit<0> b);

control C();
package P(C c);

control CImpl() {
    apply {
        sink(4w2[4+:0]);
    }
}

P(CImpl()) main;
