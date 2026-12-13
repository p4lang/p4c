/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t { bit<48> dst; bit<48> src; bit<16> kind; }
header tail_t { bit<8> value; }
struct headers_t { ethernet_t ethernet; tail_t tail; }
struct metadata_t { bit<32> seen; }

// A program may name a state noMatch. HandleNoMatch then has to pick another
// name for the state it adds to a select without a default, so the transition
// to the program's own state must not be mistaken for the synthetic one, and
// the transition to the synthetic one must not be emitted as a state name the
// helper does not define.
parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            0x88b5: walk;
            default: reject;
        }
    }
    state walk {
        meta.seen = (bit<32>)hdr.ethernet.kind;
        // No default case: HandleNoMatch adds the synthetic state, which the
        // region treats as a boundary.
        transition select(hdr.ethernet.kind) {
            0x88b6: noMatch;
            0x88b7: finish;
        }
    }
    state noMatch {
        pkt.extract(hdr.tail);
        transition finish;
    }
    state finish {
        meta.seen = meta.seen + 1;
        transition select(hdr.tail.value) {
            0x5a: accept;
            default: reject;
        }
    }
}
control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    apply {
        if (istd.parser_error != error.NoError) { drop_packet(); return; }
        if (meta.seen == 0) { drop_packet(); return; }
        send_to_port((PortId_t)1);
    }
}
control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.tail);
    }
}
PNA_NIC(Parser(), Ingress(), Deparser()) main;
