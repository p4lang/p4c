// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <v1model.p4>
#include <testgen.p4>

header H {
    bit<8> field;
}

struct Headers {
    H[4] hs;
}

struct Metadata {
    bit<3> index;
}

parser ParserImpl(packet_in pkt, out Headers hdr, inout Metadata meta,
                  inout standard_metadata_t sm) {
    state start {
        // Use a runtime value so constant folding cannot replace the indexed access.
        meta.index = (bit<3>) sm.ingress_port;
        hdr.hs[meta.index].setValid();
        transition accept;
    }
}

control IngressImpl(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
        // The reachability test restricts both input and output ports to 4 through 7.
        sm.egress_spec = sm.ingress_port;
        testgen_assert(hdr.hs[0].isValid() == (meta.index == 0) &&
                       hdr.hs[1].isValid() == (meta.index == 1) &&
                       hdr.hs[2].isValid() == (meta.index == 2) &&
                       hdr.hs[3].isValid() == (meta.index == 3));
    }
}

control EgressImpl(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {}
}

control Checksum(inout Headers hdr, inout Metadata meta) {
    apply {}
}

control DeparserImpl(packet_out pkt, in Headers hdr) {
    apply {
        pkt.emit(hdr);
    }
}

V1Switch(ParserImpl(), Checksum(), IngressImpl(), EgressImpl(), Checksum(), DeparserImpl()) main;
