// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#if __TARGET_TOFINO__ == 2
#include <t2na.p4>
#else
#include <tna.p4>
#endif

header pair_t {
    bit<16> data;
    bit<16> sum;
    bit<16> folded;
}
struct H { pair_t p; }
struct M {}

parser IP(packet_in pkt, out H h, out M m, out ingress_intrinsic_metadata_t im) {
    state start {
        pkt.extract(im);
        pkt.advance(PORT_METADATA_SIZE);
        pkt.extract(h.p);
        transition accept;
    }
}

control IG(inout H h, inout M m, in ingress_intrinsic_metadata_t im,
           in ingress_intrinsic_metadata_from_parser_t pm,
           inout ingress_intrinsic_metadata_for_deparser_t dm,
           inout ingress_intrinsic_metadata_for_tm_t tm) {
    apply { tm.ucast_egress_port = im.ingress_port; }
}

control ID(packet_out pkt, inout H h, in M m, in ingress_intrinsic_metadata_for_deparser_t dm) {
    Checksum() c;
    Checksum() other;
    apply {
        h.p.sum = c.update({h.p.data, 16w0x0129});
        // The same contribution with a wide literal starting at an odd byte offset.
        // The words 0x01ff, 0xff29 and 0x0000 sum to 0x0129 with end-around carry.
        h.p.folded = other.update({h.p.data, 8w1, 32w0xffff2900, 4w0, 4w0});
        pkt.emit(h);
    }
}

parser EP(packet_in pkt, out H h, out M m, out egress_intrinsic_metadata_t em) {
    state start {
        pkt.extract(em);
        transition accept;
    }
}

control EG(inout H h, inout M m, in egress_intrinsic_metadata_t em,
           in egress_intrinsic_metadata_from_parser_t pm,
           inout egress_intrinsic_metadata_for_deparser_t dm,
           inout egress_intrinsic_metadata_for_output_port_t om) {
    apply {}
}

control ED(packet_out pkt, inout H h, in M m, in egress_intrinsic_metadata_for_deparser_t dm) {
    apply { pkt.emit(h); }
}

Pipeline(IP(), IG(), ID(), EP(), EG(), ED()) pipe;
Switch(pipe) main;
