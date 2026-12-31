/*
 * SPDX-FileCopyrightText: 2022 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <v1model.p4>

header h_t {
  bit<32> f1;
  bit<32> f2;
}

struct headers_t {
  h_t h;
}

struct user_metadata_t {
}

parser InParser(
    packet_in pkt,
    out headers_t hdr,
    inout user_metadata_t md,
    inout standard_metadata_t ig_intr_md) {

  state start {
    pkt.extract(hdr.h);
    transition h;
  }

  state h {
    hdr.h.setValid();
    hdr.h.f1 = pkt.lookahead<bit<32>>();
    pkt.advance(40);
    hdr.h.f2 = pkt.lookahead<bit<32>>();
    pkt.advance(40 + (hdr.h.f2 & 8));
    transition accept;
  }
}

control SwitchIngress(
    inout headers_t hdr,
    inout user_metadata_t md,
    inout standard_metadata_t ig_intr_md) {

  apply {
    if (ig_intr_md.parser_error == error.PacketTooShort) {
      hdr.h.f1 = 0xFFFFFFFF;
    }
    // 12 and 17 bytes fit a lookahead, but not the advance after it. 19 bytes always fit.
    if (ig_intr_md.packet_length == 12) {
      hdr.h.f2 = 12;
    } else if (ig_intr_md.packet_length == 17) {
      hdr.h.f2 = 17;
    } else if (ig_intr_md.packet_length == 19) {
      hdr.h.f2 = 19;
    }
  }
}


control SwitchEgress(
    inout headers_t hdr,
    inout user_metadata_t md,
    inout standard_metadata_t ig_intr_md) {

  apply {} 
}


control vrfy(inout headers_t h, inout user_metadata_t meta) {
  apply { }
}

control update(inout headers_t h, inout user_metadata_t m) {
    apply { }
}

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit(h);
    }
}

V1Switch(InParser(), vrfy(), SwitchIngress(), SwitchEgress(), update(), deparser()) main;
