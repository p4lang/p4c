/*
 * SPDX-FileCopyrightText: 2026 Abhishek Agarwal
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Named arguments in reverse order, in extern constructors and calls.

#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header fields_t {
    bit<32> a;
    bit<32> b;
}

struct headers_t {
    ethernet_t ethernet;
    fields_t fields;
}

struct metadata_t {}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract(hdr.ethernet);
        pkt.extract(hdr.fields);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    Register<bit<32>, bit<32>>(initial_value = 13, size = 10) reg;
    Counter<bit<32>, bit<32>>(type = PNA_CounterType_t.PACKETS, n_counters = 16) counter;
    Meter<bit<32>>(type = PNA_MeterType_t.BYTES, n_meters = 17) meter;
    Random<bit<32>>(max = 200, min = 3) random;
    Hash<bit<32>>(PNA_HashAlgorithm_t.CRC32) hash;

    apply {
        reg.write(value = hdr.fields.b, index = hdr.fields.a);
        counter.count(hdr.fields.a);
        if (meter.execute(color = PNA_MeterColor_t.YELLOW, index = hdr.fields.a) ==
            PNA_MeterColor_t.RED) {
            drop_packet();
        }
        hdr.fields.a = random.read();
        hdr.fields.b = hash.get_hash(max = 32w9, data = { hdr.ethernet.dst }, base = 32w7);
        skb_vlan_push(vlan_tci = hdr.ethernet.kind, vlan_proto = 0x8100);
        send_to_port(istd.input_port);
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.fields);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
