// SPDX-FileCopyrightText: 2026 AnisHon
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

action stop() {
    exit;
}

control I(inout bool y);
package Top(I c);

control Write(inout bool y) {
    table t {
        actions = { stop; }
    }

    apply {
        y = t.apply().hit;
    }
}

Top(Write()) main;
