/*
 * SPDX-FileCopyrightText: 2026 Subham Shah
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <psa.p4>
#include "../common_headers.p4"

// The smallest header that does not fit. With bit<1336>, the metadata needs exactly 216 bytes.
header large_t {
    bit<1344> data;
}

struct headers {
    ethernet_t eth;
    large_t    large;
}

parser MyIP(packet_in buffer, out headers hdr, inout empty_t bp,
            in psa_ingress_parser_input_metadata_t c, in empty_t d, in empty_t e) {
    state start {
        buffer.extract(hdr.eth);
        transition accept;
    }
}

parser MyEP(packet_in buffer, out empty_t a, inout empty_t b,
            in psa_egress_parser_input_metadata_t c, in empty_t d, in empty_t e, in empty_t f) {
    state start {
        transition accept;
    }
}

control MyIC(inout headers hdr, inout empty_t bc,
             in psa_ingress_input_metadata_t c, inout psa_ingress_output_metadata_t ostd) {
    apply {
        multicast(ostd, (MulticastGroup_t) 1);
    }
}

control MyEC(inout empty_t a, inout empty_t b,
             in psa_egress_input_metadata_t c, inout psa_egress_output_metadata_t d) {
    apply { }
}

control MyID(packet_out buffer, out empty_t a, out empty_t b, out empty_t c,
             inout headers hdr, in empty_t e, in psa_ingress_output_metadata_t f) {
    apply {
        buffer.emit(hdr.eth);
    }
}

control MyED(packet_out buffer, out empty_t a, out empty_t b, inout empty_t c, in empty_t d,
             in psa_egress_output_metadata_t e, in psa_egress_deparser_input_metadata_t f) {
    apply { }
}

IngressPipeline(MyIP(), MyIC(), MyID()) ip;
EgressPipeline(MyEP(), MyEC(), MyED()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
