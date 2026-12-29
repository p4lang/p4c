// SPDX-FileCopyrightText: 2026 AnisHon
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

action flip(inout bool b) { b = !b; }

control I(out bool result);
package Top(I c);

control Example(out bool result) {
    bool flag = false;
    table t { actions = { flip(flag); } }
    apply { t.apply(); result = flag; }
}

Top(Example()) main;
