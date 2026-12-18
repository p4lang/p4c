/*
 * SPDX-FileCopyrightText: 2026 SammyRyuga
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
#ifdef EMPTY_BODY
    @tc_type[]
#endif
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

struct headers_t { ethernet_t ethernet; }
struct metadata_t { }

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action set_dst(
#ifdef NON_STRING_BODY
        @tc_type[NON_STRING_BODY]
#elif defined(EXTRA_ARGUMENT)
        @tc_type["macaddr", "extra"]
#endif
        bit<48> dst) {
        hdr.ethernet.dst = dst;
    }

    table route {
        key = {
#ifdef KEY_VALUE_BODY
            hdr.ethernet.kind : exact @tc_type[value="be16"];
#else
            hdr.ethernet.kind : exact;
#endif
        }
        actions = { set_dst; NoAction; }
    }

    apply {
        route.apply();
        send_to_port(istd.input_port);
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply { pkt.emit(hdr.ethernet); }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
