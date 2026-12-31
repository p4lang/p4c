#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ethertype;
    bit<32> clone_val;
}

header clone_header_t {
    bit<32> pkt_len;
}

struct headers_t {
    ethernet_t     ethernet;
    clone_header_t c;
}

struct metadata_t {
    @field_list(0)
    bool is_recirculated;
    bool is_recirculated_without_anno;
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        hdr.ethernet.clone_val = packet.lookahead<bit<32>>();
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    apply {
        if (meta.is_recirculated) {
            ;
        } else {
            clone_preserving_field_list(CloneType.I2E, 32w1, 8w0);
            meta.is_recirculated = true;
            meta.is_recirculated_without_anno = true;
            hdr.ethernet.src_addr = 48w0xffffffffffff;
        }
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    apply {
        hdr.ethernet.ethertype = 16w0xaaaa;
        if (meta.is_recirculated_without_anno) {
            hdr.ethernet.ethertype = 16w0xbbbb;
        }
        if (standard_metadata.instance_type == 32w1) {
            hdr.ethernet.clone_val = 32w0xcccccccc;
            hdr.c.setValid();
            hdr.c.pkt_len = standard_metadata.packet_length;
        }
    }
}

control DeparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<headers_t>(hdr);
    }
}

control verifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control computeChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

V1Switch<headers_t, metadata_t>(ParserImpl(), verifyChecksum(), ingress(), egress(), computeChecksum(), DeparserImpl()) main;
