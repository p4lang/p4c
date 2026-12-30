/*
 * SPDX-FileCopyrightText: 2026 Satyam Mishra
 *
 * SPDX-License-Identifier: Apache-2.0
 */

header H {
    bit<32> x;
}

void __compound(inout H[4] hs, inout bit<32> i) {
    hs[i].x += 1;
}

void __expression(inout H[4] hs, inout bit<32> i) {
    hs[i + 1].x = 1;
    i = 0;
    hs[i + 1].x = 2;
}
