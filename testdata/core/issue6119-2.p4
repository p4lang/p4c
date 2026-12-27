/*
 * SPDX-FileCopyrightText: 2026 Satyam Mishra
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control C() {
    apply @hidden {
        exit;
    }
}

control Entry();
package Top(Entry c);
Top(C()) main;
