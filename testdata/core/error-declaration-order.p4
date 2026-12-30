// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

// Printing this declaration before core.p4 would give BadTag the code for NoError.
error { BadTag }

parser Parse(packet_in packet, out bit<8> tag) {
    state start {
        tag = packet.lookahead<bit<8>>();
        verify(tag == 1, error.BadTag);
        transition accept;
    }
}

parser P(packet_in packet, out bit<8> tag);
package Switch(P p);
Switch(Parse()) main;
