/*
 * SPDX-FileCopyrightText: 2026 Satyam Mishra
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control Child() {
    apply { exit; }
}

control C(in bool b) {
    Child() c;
    apply {
        if (b) {
            c.apply();
        } else {
            c.apply();
        }
    }
}

control Entry(in bool b);
package Top(Entry c);
Top(C()) main;
