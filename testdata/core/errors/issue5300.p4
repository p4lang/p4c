/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

bool f(int a, int b) {
   return a ^ b == 0; // HERE
}
extern void g(in bool t);

control C(int a, int b);
package P(C c);
control CImpl(int a, int b) {
  apply {
    bool local = f(a, b);
    g(local);
  }
}
P(CImpl ()) main;
