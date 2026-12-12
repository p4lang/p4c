/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control C();
package P(C c);
control MyC()() { apply {} }
parser MyP()() { state start { transition accept; } }

action a() { MyC.apply(); }
void f() { MyC.apply(); }
const bool x = MyC.apply();

parser Q()() {
    state start {
        MyP.apply();
        transition accept;
    }
}

control D()() {
    action b() { MyC.apply(); }
    apply {
        MyC.apply();
        a();
        b();
        f();
    }
}

P(D()) main;
