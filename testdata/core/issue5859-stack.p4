/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// In a parser, stack.last and stack.next may reject, so the write to hdr.r.x before them stays.

#include <core.p4>

header H {
    bit<8> x;
}

struct headers_t {
    H r;
    H[1] s;
}

parser P<T>(packet_in pkt, out T hdr);
control D<T>(packet_out pkt, in T hdr);
package top<T>(P<T> p, D<T> d);

parser ParserImpl(packet_in pkt, out headers_t hdr) {
    state start {
        pkt.extract(hdr.r);
        // This does not move nextIndex, so hdr.s.last is out of bounds.
        hdr.s[0] = hdr.r;
        transition select(hdr.r.x) {
            0: read_last;
            1: set_next;
            2: slice_next;
            default: select_last;
        }
    }

    state read_last {
        hdr.r.x = 1;
        hdr.r.x = hdr.s.last.x;
        transition accept;
    }

    state set_next {
        // This fills the stack, so hdr.s.next below is out of bounds.
        pkt.extract(hdr.s.next);
        hdr.r.x = 2;
        hdr.s.next.setValid();
        hdr.r.x = 4;
        transition accept;
    }

    // Both slices cover the same bits, but of different fields.
    state slice_next {
        pkt.extract(hdr.s.next);
        hdr.r.x[3:0] = 1;
        hdr.s.next.x[3:0] = 2;
        hdr.r.x = 3;
        transition accept;
    }

    state select_last {
        hdr.r.x = 5;
        transition select(hdr.s.last.x) {
            0: last_zero;
            default: last_other;
        }
    }

    state last_zero {
        hdr.r.x = 6;
        transition accept;
    }

    state last_other {
        hdr.r.x = 7;
        transition accept;
    }
}

control deparser(packet_out pkt, in headers_t hdr) {
    apply {
        pkt.emit(hdr.r);
        pkt.emit(hdr.s);
    }
}

top(ParserImpl(), deparser()) main;
