/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

header h {}

bool f() {
    return ((h) { }).isValid(_);
}

control C();
package P(C c);

control CImpl() {
    apply {
        f();
    }
}

P(CImpl()) main;
