#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ethertype;
    bit<16> fcs;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    bit<16> peeked;
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        meta.peeked = packet.lookahead<bit<16>>();
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_verify_checksum_with_payload37() {
        mark_to_drop(standard_metadata);
    }
    @hidden action bmv2_verify_checksum_with_payload41() {
        hdr.ethernet.ethertype = 16w0xbbbb;
    }
    @hidden action bmv2_verify_checksum_with_payload43() {
        standard_metadata.egress_spec = 9w1;
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload37 {
        actions = {
            bmv2_verify_checksum_with_payload37();
        }
        const default_action = bmv2_verify_checksum_with_payload37();
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload41 {
        actions = {
            bmv2_verify_checksum_with_payload41();
        }
        const default_action = bmv2_verify_checksum_with_payload41();
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload43 {
        actions = {
            bmv2_verify_checksum_with_payload43();
        }
        const default_action = bmv2_verify_checksum_with_payload43();
    }
    apply {
        if (standard_metadata.checksum_error == 1w1) {
            tbl_bmv2_verify_checksum_with_payload37.apply();
        } else {
            if (hdr.ethernet.ethertype == 16w0xaaaa && meta.peeked == 16w0x1234) {
                tbl_bmv2_verify_checksum_with_payload41.apply();
            }
            tbl_bmv2_verify_checksum_with_payload43.apply();
        }
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    apply {
    }
}

control DeparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
}

struct tuple_0 {
    bit<48> f0;
    bit<48> f1;
    bit<16> f2;
}

control verifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
        verify_checksum_with_payload<tuple_0, bit<16>>(hdr.ethernet.isValid(), (tuple_0){f0 = hdr.ethernet.dst_addr,f1 = hdr.ethernet.src_addr,f2 = hdr.ethernet.ethertype}, hdr.ethernet.fcs, HashAlgorithm.csum16);
    }
}

control computeChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
        update_checksum_with_payload<tuple_0, bit<16>>(hdr.ethernet.isValid(), (tuple_0){f0 = hdr.ethernet.dst_addr,f1 = hdr.ethernet.src_addr,f2 = hdr.ethernet.ethertype}, hdr.ethernet.fcs, HashAlgorithm.csum16);
    }
}

V1Switch<headers_t, metadata_t>(ParserImpl(), verifyChecksum(), ingress(), egress(), computeChecksum(), DeparserImpl()) main;
