/*
 * SPDX-FileCopyrightText: 2026 ctrl-cmf
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The default value of an extern constructor parameter has the wrong type.
struct S {}
extern E {
    E(list<S> data = "ParserInvalidArgument");
}

control C();
package P(C c);
control MyC() {
    apply {}
}
P(MyC()) main;
