// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

header H {
    bit<8> value;
}

control Deparser(packet_out packet, in H a, in H b, in H c) {
    apply {
        packet.emit<tuple<H, tuple<H, H>>>({a, {b, c}});
    }
}

control D(packet_out packet, in H a, in H b, in H c);
package Switch(D d);
Switch(Deparser()) main;
