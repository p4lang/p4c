/*
 * SPDX-FileCopyrightText: 2026 Pantherun Technologies
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header H { bit<8> value; }

struct Headers {
    H hdr1;
    H hdr2;
    H hdr3;
}

struct Metadata {}

parser TestParser(packet_in packet, out Headers hdr, inout Metadata meta,
              inout standard_metadata_t sm) {
    state start {
        packet.extract(hdr.hdr1);
        packet.extract(hdr.hdr2);
        packet.extract(hdr.hdr3);
        transition accept;
    }
}

control TestVerifyChecksum(inout Headers hdr, inout Metadata meta) {
    apply {}
}

control TestIngress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply { sm.egress_spec = 1; }
}

control TestEgress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {}
}

control TestComputeChecksum(inout Headers hdr, inout Metadata meta) {
    apply {}
}

control TestDeparser(packet_out packet, in Headers hdr) {
    apply { packet.emit({hdr.hdr1, {hdr.hdr2, hdr.hdr3}}); }
}

V1Switch(TestParser(), TestVerifyChecksum(), TestIngress(), TestEgress(), TestComputeChecksum(), TestDeparser()) main;
