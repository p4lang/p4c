/*
 * SPDX-FileCopyrightText: 2026 ctrl-cmf
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The default value of a package parameter has the wrong type, even
// though the default is never used.
control C();
control MyC() {
    apply {}
}
package top(C ck = true);
top(MyC()) main;
