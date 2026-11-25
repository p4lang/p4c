/*
 * SPDX-FileCopyrightText: 2026 Pantherun Technologies
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header H { bit<8> value; }

control Deparser(packet_out packet, in H hdr, in bit<8> value) {
    tuple<H, bit<8>> pair;
    apply {
        pair = {hdr, value};
        packet.emit(value);
        packet.emit({hdr, value});
        packet.emit(pair);
    }
}

control D(packet_out packet, in H hdr, in bit<8> value);
package Test(D deparser);
Test(Deparser()) main;
