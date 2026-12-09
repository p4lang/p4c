/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

header h_t { bit<8> f; }
header_union hu_t { h_t h1; h_t h2; }

control C() {
    action a(in h_t h, in hu_t hu) {}

    table t {
        actions = { a((h_t){#}, (hu_t){#}); }
        default_action = a((h_t){#}, (hu_t){#});
    }

    apply {
        t.apply();
    }
}

control proto();
package top(proto p);

top(C()) main;
