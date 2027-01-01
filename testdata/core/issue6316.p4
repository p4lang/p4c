/*
 * SPDX-FileCopyrightText: 2026 Ashutosh
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern bit<8> readByte(inout bit<8> x);

typedef tuple<bit<8>, tuple<bit<8>, bit<8>>> Key;

parser P(inout bit<8> x, in Key expected) {
    state start {
        // The two reads of x must stay on opposite sides of the call.
        transition select(x, { readByte(x), x }) {
            (8w0, { 8w1, 8w2 }): matched;
            (8w3, _): accept;
            (8w5, expected[1]): matched;
            expected: matched;
            default: reject;
        }
    }

    state matched {
        x = 4;
        transition accept;
    }
}

parser Proto(inout bit<8> x, in Key expected);
package Top(Proto p);
Top(P()) main;
