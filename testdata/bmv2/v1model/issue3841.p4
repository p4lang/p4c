// SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <v1model.p4>

header h_t {
    bit<128> f;
}

struct headers_t {
    h_t h;
}

struct metadata_t {}

parser p(packet_in packet, out headers_t hdr, inout metadata_t meta,
        inout standard_metadata_t std_meta) {
    state start {
        packet.extract(hdr.h);
        transition accept;
    }
}

control verifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {}
}

control ingress(inout headers_t hdr, inout metadata_t meta,
                inout standard_metadata_t std_meta) {
    action a_hit() {
        std_meta.egress_spec = 1;
    }
    action a_miss() {
        std_meta.egress_spec = 2;
    }
    table t {
        key = {
            hdr.h.f : lpm;
        }
        actions = {
            a_hit;
            a_miss;
        }
        const entries = {
            128w0x20000000000000000000000000000000 &&& 128w0xE0000000000000000000000000000000 : a_hit();
        }
        const default_action = a_miss();
    }
    apply {
        t.apply();
    }
}

control egress(inout headers_t hdr, inout metadata_t meta,
               inout standard_metadata_t std_meta) {
    apply {}
}

control updateChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {}
}

control deparser(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit(hdr.h);
    }
}

V1Switch(p(), verifyChecksum(), ingress(), egress(), updateChecksum(),
         deparser()) main;
