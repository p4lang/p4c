/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern bit<8> f(in bit<8> v);

control C(inout bit<8> x, in bit<8> y, in bool b) {
    apply {
        if ((b ? { x, y } : { 8w3, 8w4 }) == { y, 8w2 }) {
            x = 1;
        }
        if ({ x, 8w5 } != (b ? { y, 8w6 } : { 8w7, x })) {
            x = 2;
        }
        // The call moves the list to a temporary variable.
        x = (b ? { 8w1, f(x) } : { 8w3, y })[1];
    }
}

control CT(inout bit<8> x, in bit<8> y, in bool b);
package Top(CT c);

Top(C()) main;
