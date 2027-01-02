#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ethertype;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    @field_list(0)
    bool is_recirculated;
    bool is_recirculated_without_anno;
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_recirculate_preserving_field_list35() {
        standard_metadata.egress_spec = 9w1;
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list35 {
        actions = {
            bmv2_recirculate_preserving_field_list35();
        }
        const default_action = bmv2_recirculate_preserving_field_list35();
    }
    apply {
        tbl_bmv2_recirculate_preserving_field_list35.apply();
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_recirculate_preserving_field_list51() {
        random<bit<48>>(hdr.ethernet.dst_addr, 48w0, 48w0xffffffffffff);
        truncate(32w32);
        truncate(32w20);
        truncate(32w24);
    }
    @hidden action bmv2_recirculate_preserving_field_list61() {
        hdr.ethernet.ethertype = 16w0xbbbb;
    }
    @hidden action bmv2_recirculate_preserving_field_list57() {
        hdr.ethernet.ethertype = 16w0xaaaa;
    }
    @hidden action bmv2_recirculate_preserving_field_list43() {
        truncate(32w16);
        recirculate_preserving_field_list(8w0);
        meta.is_recirculated = true;
        meta.is_recirculated_without_anno = true;
        hdr.ethernet.src_addr = 48w0xffffffffffff;
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list51 {
        actions = {
            bmv2_recirculate_preserving_field_list51();
        }
        const default_action = bmv2_recirculate_preserving_field_list51();
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list57 {
        actions = {
            bmv2_recirculate_preserving_field_list57();
        }
        const default_action = bmv2_recirculate_preserving_field_list57();
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list61 {
        actions = {
            bmv2_recirculate_preserving_field_list61();
        }
        const default_action = bmv2_recirculate_preserving_field_list61();
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list43 {
        actions = {
            bmv2_recirculate_preserving_field_list43();
        }
        const default_action = bmv2_recirculate_preserving_field_list43();
    }
    apply {
        if (meta.is_recirculated) {
            if (hdr.ethernet.isValid() && hdr.ethernet.ethertype == 16w0x800) {
                tbl_bmv2_recirculate_preserving_field_list51.apply();
            }
            tbl_bmv2_recirculate_preserving_field_list57.apply();
            if (meta.is_recirculated_without_anno) {
                tbl_bmv2_recirculate_preserving_field_list61.apply();
            } else {
                ;
            }
        } else {
            tbl_bmv2_recirculate_preserving_field_list43.apply();
        }
    }
}

control DeparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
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
