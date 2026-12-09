/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern void g(in bool t);

control C(int a, int b);
package P(C c);
control CImpl(int a, int b) {
    apply {
        g((a & b) == 0);
        g((a | b) == 0);
        g((a & 3) == 0);
    }
}
P(CImpl()) main;
