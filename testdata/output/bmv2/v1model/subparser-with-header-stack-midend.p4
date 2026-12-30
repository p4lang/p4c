#include <core.p4>

error {
    BadHeaderType
}
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header h1_t {
    bit<8> hdr_type;
    bit<8> op1;
    bit<8> op2;
    bit<8> op3;
    bit<8> h2_valid_bits;
    bit<8> next_hdr_type;
}

header h2_t {
    bit<8> hdr_type;
    bit<8> f1;
    bit<8> f2;
    bit<8> next_hdr_type;
}

header h3_t {
    bit<8> hdr_type;
    bit<8> data;
}

struct headers {
    h1_t    h1;
    h2_t[5] h2;
    h3_t    h3;
}

struct metadata {
}

parser parserI(packet_in pkt, out headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<h1_t>(hdr.h1);
        verify(hdr.h1.hdr_type == 8w1, error.BadHeaderType);
        transition select(hdr.h1.next_hdr_type) {
            8w2: parse_first_h2;
            8w3: parse_h3;
            default: accept;
        }
    }
    state parse_first_h2 {
        pkt.extract<h2_t>(hdr.h2.next);
        verify(hdr.h2.last.hdr_type == 8w2, error.BadHeaderType);
        transition select(hdr.h2.last.next_hdr_type) {
            8w2: parse_other_h2;
            8w3: parse_h3;
            default: accept;
        }
    }
    state parse_other_h2 {
        pkt.extract<h2_t>(hdr.h2.next);
        verify(hdr.h2.last.hdr_type == 8w2, error.BadHeaderType);
        transition select(hdr.h2.last.next_hdr_type) {
            8w2: parse_other_h2;
            8w3: parse_h3;
            default: accept;
        }
    }
    state parse_h3 {
        pkt.extract<h3_t>(hdr.h3);
        verify(hdr.h3.hdr_type == 8w3, error.BadHeaderType);
        transition accept;
    }
}

control cIngress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    @hidden action subparserwithheaderstack108() {
        hdr.h1.h2_valid_bits[0:0] = 1w1;
    }
    @hidden action subparserwithheaderstack106() {
        hdr.h1.h2_valid_bits = 8w0;
    }
    @hidden action subparserwithheaderstack111() {
        hdr.h1.h2_valid_bits[1:1] = 1w1;
    }
    @hidden action subparserwithheaderstack114() {
        hdr.h1.h2_valid_bits[2:2] = 1w1;
    }
    @hidden action subparserwithheaderstack117() {
        hdr.h1.h2_valid_bits[3:3] = 1w1;
    }
    @hidden action subparserwithheaderstack120() {
        hdr.h1.h2_valid_bits[4:4] = 1w1;
    }
    @hidden table tbl_subparserwithheaderstack106 {
        actions = {
            subparserwithheaderstack106();
        }
        const default_action = subparserwithheaderstack106();
    }
    @hidden table tbl_subparserwithheaderstack108 {
        actions = {
            subparserwithheaderstack108();
        }
        const default_action = subparserwithheaderstack108();
    }
    @hidden table tbl_subparserwithheaderstack111 {
        actions = {
            subparserwithheaderstack111();
        }
        const default_action = subparserwithheaderstack111();
    }
    @hidden table tbl_subparserwithheaderstack114 {
        actions = {
            subparserwithheaderstack114();
        }
        const default_action = subparserwithheaderstack114();
    }
    @hidden table tbl_subparserwithheaderstack117 {
        actions = {
            subparserwithheaderstack117();
        }
        const default_action = subparserwithheaderstack117();
    }
    @hidden table tbl_subparserwithheaderstack120 {
        actions = {
            subparserwithheaderstack120();
        }
        const default_action = subparserwithheaderstack120();
    }
    apply {
        tbl_subparserwithheaderstack106.apply();
        if (hdr.h2[0].isValid()) {
            tbl_subparserwithheaderstack108.apply();
        }
        if (hdr.h2[1].isValid()) {
            tbl_subparserwithheaderstack111.apply();
        }
        if (hdr.h2[2].isValid()) {
            tbl_subparserwithheaderstack114.apply();
        }
        if (hdr.h2[3].isValid()) {
            tbl_subparserwithheaderstack117.apply();
        }
        if (hdr.h2[4].isValid()) {
            tbl_subparserwithheaderstack120.apply();
        }
    }
}

control cEgress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    apply {
    }
}

control vc(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control uc(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control DeparserI(packet_out packet, in headers hdr) {
    apply {
        packet.emit<h1_t>(hdr.h1);
        packet.emit<h2_t>(hdr.h2[0]);
        packet.emit<h2_t>(hdr.h2[1]);
        packet.emit<h2_t>(hdr.h2[2]);
        packet.emit<h2_t>(hdr.h2[3]);
        packet.emit<h2_t>(hdr.h2[4]);
        packet.emit<h3_t>(hdr.h3);
    }
}

V1Switch<headers, metadata>(parserI(), vc(), cIngress(), cEgress(), uc(), DeparserI()) main;
