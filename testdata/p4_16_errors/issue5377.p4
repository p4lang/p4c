/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern register<T> {}
typedef register<_> Mac_table;

struct Headers {
  Mac_table tbl;
}

control C(inout Headers h);
control c1(inout Headers h)() {
  apply {}
}
package P(C c);
P(c1()) main;
