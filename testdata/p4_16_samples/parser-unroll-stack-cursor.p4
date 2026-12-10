// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

@command_line("--loopsUnroll")
header H { bit<8> value; }

parser Parse(packet_in pkt, out H[3] hs, out bit<8> saved) {
    state start {
        // An indexed extract makes the header valid but does not advance next.
        pkt.extract(hs[0]);
        saved = hs.next.value;
        hs.next.setInvalid();
        pkt.extract(hs.next);
        hs.next = { saved };
        // Both accesses designate element 1. Only the extract above advances next.
        saved = hs.next.value + (bit<8>)hs.lastIndex;
        transition accept;
    }
}

parser P(packet_in pkt, out H[3] hs, out bit<8> saved);
package Top(P p);
Top(Parse()) main;
