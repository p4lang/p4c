// SPDX-FileCopyrightText: 2026 AnisHon
// SPDX-License-Identifier: Apache-2.0

control I(in bool x, out bool y);

package Top(I c);

control Write(in bool x, out bool y) {
    action set(bool b) { y = b; }
    apply { set(x); }
}

Top(Write()) main;
