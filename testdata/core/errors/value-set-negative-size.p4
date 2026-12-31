/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

const int NEGATIVE_SIZE = -4;

header H {
    bit<8> f;
}

parser p(packet_in pk, out H h) {
    value_set<bit<8>>(-1) literal;
    value_set<bit<8>>(NEGATIVE_SIZE) named;

    state start {
        pk.extract(h);
        transition select(h.f) {
            literal: accept;
            named: accept;
            default: reject;
        }
    }
}

parser P(packet_in pk, out H h);
package top(P p);

top(p()) main;
