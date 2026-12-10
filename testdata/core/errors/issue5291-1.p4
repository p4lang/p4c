/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

control C() {
    action a() {}

    table t {
        actions = { a; }
        a = 1;
        const default_action = a();
    }

    apply { t.apply(); }
}

control CT();
package P(CT c);
P(C()) main;
