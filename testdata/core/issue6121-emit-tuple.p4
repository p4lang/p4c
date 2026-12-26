/*
 * SPDX-FileCopyrightText: 2026 Pantherun Technologies
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

header H { bit<8> value; }

control Deparser(packet_out packet, in H hdr1, in H hdr2) {
    tuple<H, H> pair;
    apply {
        pair = {hdr1, hdr2};
        packet.emit(pair);
    }
}

control D(packet_out packet, in H hdr1, in H hdr2);
package Test(D deparser);
Test(Deparser()) main;
