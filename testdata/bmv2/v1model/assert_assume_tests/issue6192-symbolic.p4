// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <v1model.p4>

header H {
    bit<8> field;
}

struct Headers {
    H[4] hs;
}

struct Metadata {
    bool before;
    bool after;
}

parser ParserImpl(packet_in pkt, out Headers hdr, inout Metadata meta,
                  inout standard_metadata_t sm) {
    state start {
        // These independent indices must not create paths for identical states.
        meta.before = hdr.hs[sm.ingress_port[1:0]].isValid();
        hdr.hs[sm.ingress_port[3:2]].setInvalid();
        hdr.hs[0].setValid();
        hdr.hs[1].setValid();
        hdr.hs[sm.ingress_port[4:4]].setValid();
        meta.after = hdr.hs[sm.ingress_port[6:5]].isValid();
        transition accept;
    }
}

control IngressImpl(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
        if (meta.before || meta.after) {
            mark_to_drop(sm);
        }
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
