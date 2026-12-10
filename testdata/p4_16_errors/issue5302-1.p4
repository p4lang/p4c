/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern void sink(in bit<4> b);

control C();
package P(C c);

control CImpl() {
    apply {
        sink(4w2[6+:4]);
    }
}

P(CImpl()) main;
