/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// The pna_idle_timeout table property with NOTIFY_CONTROL, NO_TIMEOUT and
// without it. support_timeout is a v1model property, so PNA ignores it.

#include <core.p4>
#include <bmv2/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

parser MainParserImpl(packet_in packet,
                      out headers_t hdr,
                      inout metadata_t meta,
                      in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract(hdr.ethernet);
        transition accept;
    }
}

control MainControlImpl(inout headers_t hdr,
                        inout metadata_t meta,
                        in pna_main_input_metadata_t istd,
                        inout pna_main_output_metadata_t ostd) {
    action forward(PortId_t port) {
        send_to_port(port);
    }

    table tbl_idle_timeout {
        key = { hdr.ethernet.dst: exact; }
        actions = { forward; NoAction; }
        pna_idle_timeout = PNA_IdleTimeout_t.NOTIFY_CONTROL;
    }

    table tbl_no_idle_timeout {
        key = { hdr.ethernet.src: exact; }
        actions = { forward; NoAction; }
        pna_idle_timeout = PNA_IdleTimeout_t.NO_TIMEOUT;
    }

    table tbl_no_idle_timeout_prop {
        key = { hdr.ethernet.etherType: exact; }
        actions = { forward; NoAction; }
    }

    table tbl_v1model_property {
        key = { hdr.ethernet.dst: exact; }
        actions = { forward; NoAction; }
        support_timeout = true;
    }

    apply {
        send_to_port((PortId_t) 1);
        tbl_idle_timeout.apply();
        tbl_no_idle_timeout.apply();
        tbl_no_idle_timeout_prop.apply();
        tbl_v1model_property.apply();
    }
}

control MainDeparserImpl(packet_out packet,
                         inout headers_t hdr,
                         in metadata_t meta,
                         in pna_main_output_metadata_t ostd) {
    apply {
        packet.emit(hdr.ethernet);
    }
}

PNA_NIC(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
