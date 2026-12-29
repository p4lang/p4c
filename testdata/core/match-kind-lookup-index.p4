// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

const bit<32> precedingDeclaration = 42;

match_kind {
    optional
}

match_kind {
    other_kind
}

struct meta_t {
    error e1;
    error e2;
}

control C(inout meta_t m);
package top(C c);

control MyControl(inout meta_t m) {
    action noop() {}

    table t_exact {
        key = { m.e1 : exact; }
        actions = { noop; }
    }
    table t_optional {
        key = { m.e2 : optional;
                m.e1 : optional; }
        actions = { noop; }
    }

    apply {
        t_exact.apply();
        t_optional.apply();
    }
}

top(MyControl()) main;
