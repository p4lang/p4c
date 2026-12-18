/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

struct pair_t {
    @deprecated("use second")
    bit<8> first;
    bit<8> second;
}

control C();
control cc() {
    pair_t p;
    apply {
        p = { first = 0, second = 0 };
        p.second = p.first;
    }
}
package top(C c);
top(cc()) main;
