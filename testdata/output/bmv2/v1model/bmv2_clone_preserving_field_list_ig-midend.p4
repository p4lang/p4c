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
    @hidden action bmv2_clone_preserving_field_list_ig44() {
        clone_preserving_field_list(CloneType.I2E, 32w1, 8w0);
        meta.is_recirculated = true;
        meta.is_recirculated_without_anno = true;
        hdr.ethernet.src_addr = 48w0xffffffffffff;
    }
    @hidden table tbl_bmv2_clone_preserving_field_list_ig44 {
        actions = {
            bmv2_clone_preserving_field_list_ig44();
        }
        const default_action = bmv2_clone_preserving_field_list_ig44();
    }
    apply {
        if (meta.is_recirculated) {
            ;
        } else {
            tbl_bmv2_clone_preserving_field_list_ig44.apply();
        }
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_clone_preserving_field_list_ig57() {
        hdr.ethernet.ethertype = 16w0xbbbb;
    }
    @hidden action bmv2_clone_preserving_field_list_ig54() {
        hdr.ethernet.ethertype = 16w0xaaaa;
    }
    @hidden action bmv2_clone_preserving_field_list_ig60() {
        hdr.ethernet.clone_val = 32w0xcccccccc;
        hdr.c.setValid();
        hdr.c.pkt_len = standard_metadata.packet_length;
    }
    @hidden table tbl_bmv2_clone_preserving_field_list_ig54 {
        actions = {
            bmv2_clone_preserving_field_list_ig54();
        }
        const default_action = bmv2_clone_preserving_field_list_ig54();
    }
    @hidden table tbl_bmv2_clone_preserving_field_list_ig57 {
        actions = {
            bmv2_clone_preserving_field_list_ig57();
        }
        const default_action = bmv2_clone_preserving_field_list_ig57();
    }
    @hidden table tbl_bmv2_clone_preserving_field_list_ig60 {
        actions = {
            bmv2_clone_preserving_field_list_ig60();
        }
        const default_action = bmv2_clone_preserving_field_list_ig60();
    }
    apply {
        tbl_bmv2_clone_preserving_field_list_ig54.apply();
        if (meta.is_recirculated_without_anno) {
            tbl_bmv2_clone_preserving_field_list_ig57.apply();
        }
        if (standard_metadata.instance_type == 32w1) {
            tbl_bmv2_clone_preserving_field_list_ig60.apply();
        }
    }
}

control DeparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
        packet.emit<clone_header_t>(hdr.c);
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
