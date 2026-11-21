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
    @hidden action bmv2_recirculate_preserving_field_list52() {
        hdr.ethernet.ethertype = 16w0xbbbb;
    }
    @hidden action bmv2_recirculate_preserving_field_list48() {
        hdr.ethernet.ethertype = 16w0xaaaa;
    }
    @hidden action bmv2_recirculate_preserving_field_list42() {
        recirculate_preserving_field_list(8w0);
        meta.is_recirculated = true;
        meta.is_recirculated_without_anno = true;
        hdr.ethernet.src_addr = 48w0xffffffffffff;
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list48 {
        actions = {
            bmv2_recirculate_preserving_field_list48();
        }
        const default_action = bmv2_recirculate_preserving_field_list48();
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list52 {
        actions = {
            bmv2_recirculate_preserving_field_list52();
        }
        const default_action = bmv2_recirculate_preserving_field_list52();
    }
    @hidden table tbl_bmv2_recirculate_preserving_field_list42 {
        actions = {
            bmv2_recirculate_preserving_field_list42();
        }
        const default_action = bmv2_recirculate_preserving_field_list42();
    }
    apply {
        if (meta.is_recirculated) {
            tbl_bmv2_recirculate_preserving_field_list48.apply();
            if (meta.is_recirculated_without_anno) {
                tbl_bmv2_recirculate_preserving_field_list52.apply();
            } else {
                ;
            }
        } else {
            tbl_bmv2_recirculate_preserving_field_list42.apply();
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
