/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Each packet calls meter0.execute() three times for index 0. The first two
// calls must update the meter although the program ignores their results. The
// program writes the color from the third call to the EtherType: GREEN 1,
// YELLOW 2, RED 3. It also ignores the results of dmeter.execute() and
// random0.read().

#include <core.p4>
#include <bmv2/psa.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct empty_metadata_t {
}

struct metadata_t {
}

struct headers_t {
    ethernet_t ethernet;
}

parser IngressParserImpl(packet_in pkt,
                         out headers_t hdr,
                         inout metadata_t user_meta,
                         in psa_ingress_parser_input_metadata_t istd,
                         in empty_metadata_t resubmit_meta,
                         in empty_metadata_t recirculate_meta) {
    state start {
        pkt.extract(hdr.ethernet);
        transition accept;
    }
}

control cIngress(inout headers_t hdr,
                 inout metadata_t user_meta,
                 in    psa_ingress_input_metadata_t  istd,
                 inout psa_ingress_output_metadata_t ostd) {
    Meter<bit<8>>(2, PSA_MeterType_t.PACKETS) meter0;
    Random<bit<8>>(1, 5) random0;
    DirectMeter(PSA_MeterType_t.PACKETS) dmeter;

    action set_src(bit<48> src) {
        dmeter.execute();
        hdr.ethernet.src = src;
    }

    table metered {
        key = { hdr.ethernet.dst: exact; }
        actions = { set_src; NoAction; }
        psa_direct_meter = dmeter;
        default_action = NoAction();
    }

    apply {
        send_to_port(ostd, (PortId_t) 1);
        metered.apply();
        random0.read();
        PSA_MeterColor_t unused = meter0.execute(0);
        // The index differs from the value of GREEN to detect swapped arguments.
        meter0.execute(0, PSA_MeterColor_t.GREEN);
        PSA_MeterColor_t color = meter0.execute(0);
        if (color == PSA_MeterColor_t.GREEN) {
            hdr.ethernet.etherType = 1;
        } else if (color == PSA_MeterColor_t.YELLOW) {
            hdr.ethernet.etherType = 2;
        } else {
            hdr.ethernet.etherType = 3;
        }
    }
}

parser EgressParserImpl(packet_in buffer,
                        out headers_t hdr,
                        inout metadata_t user_meta,
                        in psa_egress_parser_input_metadata_t istd,
                        in empty_metadata_t normal_meta,
                        in empty_metadata_t clone_i2e_meta,
                        in empty_metadata_t clone_e2e_meta) {
    state start {
        buffer.extract(hdr.ethernet);
        transition accept;
    }
}

control cEgress(inout headers_t hdr,
                inout metadata_t user_meta,
                in    psa_egress_input_metadata_t  istd,
                inout psa_egress_output_metadata_t ostd) {
    apply { }
}

control IngressDeparserImpl(packet_out buffer,
                            out empty_metadata_t clone_i2e_meta,
                            out empty_metadata_t resubmit_meta,
                            out empty_metadata_t normal_meta,
                            inout headers_t hdr,
                            in metadata_t meta,
                            in psa_ingress_output_metadata_t istd) {
    apply {
        buffer.emit(hdr.ethernet);
    }
}

control EgressDeparserImpl(packet_out buffer,
                           out empty_metadata_t clone_e2e_meta,
                           out empty_metadata_t recirculate_meta,
                           inout headers_t hdr,
                           in metadata_t meta,
                           in psa_egress_output_metadata_t istd,
                           in psa_egress_deparser_input_metadata_t edstd) {
    apply {
        buffer.emit(hdr.ethernet);
    }
}

IngressPipeline(IngressParserImpl(), cIngress(), IngressDeparserImpl()) ip;

EgressPipeline(EgressParserImpl(), cEgress(), EgressDeparserImpl()) ep;

PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
