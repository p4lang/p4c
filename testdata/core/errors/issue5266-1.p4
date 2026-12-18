/*
 * SPDX-FileCopyrightText: 2026 ctrl-cmf
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The default value of an extern function parameter has the wrong type.
extern void f(in bit<32> data = { true, false });

control C();
package P(C c);
control MyC() {
    apply {}
}
P(MyC()) main;
