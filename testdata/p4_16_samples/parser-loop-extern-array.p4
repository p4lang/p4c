// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

header Item {
    bit<8> more;
}

extern Counter<T> {
    Counter(T initial);
    void count();
}

parser Parse(packet_in pkt, out Item[2] items) {
    Counter(8w0) counters[2];
    state start {
        transition read_item;
    }
    state read_item {
        pkt.extract(items.next);
        counters[0].count();
        transition select(items.last.more) {
            0: accept;
            1: read_item1;
            2: stateOutOfBound;
            default: read_item;
        }
    }
    state read_item1 {
        counters[1].count();
        transition stateOutOfBound;
    }
    state stateOutOfBound {
        counters[0].count();
        transition accept;
    }
}

parser P(packet_in pkt, out Item[2] items);
package Top(P p);
Top(Parse()) main;
