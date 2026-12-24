/*
 * SPDX-FileCopyrightText: 2026 Satyam Mishra
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control Child(inout bit<8> x) {
    apply {
        if (x == 0) {
            exit;
        }
        x = 1;
    }
}

control C(inout bit<8> x) {
    Child() c;
    apply {
        c.apply(x);
        c.apply(x);
    }
}

control Entry(inout bit<8> x);
package Top(Entry c);
Top(C()) main;
