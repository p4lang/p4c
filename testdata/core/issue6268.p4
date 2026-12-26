/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The bounds of a for-in range are evaluated once, from left to right, before the first iteration.

#include <core.p4>
control generic<M>(inout M m);
package top<M>(generic<M> c);

extern bit<8> limit(in bit<8> x);
extern bit<8> next(inout bit<8> x);

header t1 {
    bit<8>      x;
    bit<8>      upper;
    bit<8>      lower;
    bit<8>      both;
    bit<8>      saved;
    bit<8>      nested;
}

struct headers_t {
    t1          head;
}

control c(inout headers_t hdrs) {
    apply {
        // Call in the upper bound.
        for (bit<8> i in 8w1 .. limit(hdrs.head.x)) {
            hdrs.head.upper = hdrs.head.upper + i;
        }
        // Call in the lower bound.
        for (bit<8> i in limit(hdrs.head.x) .. 8w200) {
            hdrs.head.lower = hdrs.head.lower + i;
        }
        // Calls in both bounds, and a body that changes their argument.
        for (bit<8> i in next(hdrs.head.x) .. next(hdrs.head.x)) {
            hdrs.head.both = hdrs.head.both + next(hdrs.head.x);
        }
        // The lower bound must be read before the call changes it.
        for (bit<8> i in hdrs.head.x .. next(hdrs.head.x)) {
            hdrs.head.saved = hdrs.head.saved + i;
        }
        // The inner bound is evaluated again in each iteration of the outer loop.
        for (bit<8> i in 8w1 .. limit(hdrs.head.x)) {
            for (bit<8> j in i .. limit(i)) {
                hdrs.head.nested = hdrs.head.nested + j;
            }
        }
    }
}

top(c()) main;
