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
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_verify_checksum_with_payload34() {
        mark_to_drop(standard_metadata);
    }
    @hidden action bmv2_verify_checksum_with_payload38() {
        hdr.ethernet.ethertype = 16w0xbbbb;
    }
    @hidden action bmv2_verify_checksum_with_payload40() {
        standard_metadata.egress_spec = 9w1;
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload34 {
        actions = {
            bmv2_verify_checksum_with_payload34();
        }
        const default_action = bmv2_verify_checksum_with_payload34();
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload38 {
        actions = {
            bmv2_verify_checksum_with_payload38();
        }
        const default_action = bmv2_verify_checksum_with_payload38();
    }
    @hidden table tbl_bmv2_verify_checksum_with_payload40 {
        actions = {
            bmv2_verify_checksum_with_payload40();
        }
        const default_action = bmv2_verify_checksum_with_payload40();
    }
    apply {
        if (standard_metadata.checksum_error == 1w1) {
            tbl_bmv2_verify_checksum_with_payload34.apply();
        } else {
            if (hdr.ethernet.ethertype == 16w0xaaaa) {
                tbl_bmv2_verify_checksum_with_payload38.apply();
            }
            tbl_bmv2_verify_checksum_with_payload40.apply();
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
