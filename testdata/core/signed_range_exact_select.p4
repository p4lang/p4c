/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header h_t {
    int<32> data;
}

parser p0(packet_in p, out h_t h) {
    value_set<int<32>>(4) values;
    state start {
        p.extract(h);
        transition select(h.data) {
            5..9: accept;
            -4 &&& -4: accept;
            -1: accept;
            values: accept;
            default: reject;
        }
    }
}

parser proto(packet_in p, out h_t h);
package top(proto _p);

top(p0()) main;
