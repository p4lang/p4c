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
    @hidden action bmv2_clone_twice40() {
        clone(CloneType.I2E, 32w1);
        hdr.ethernet.src_addr = 48w0xffffffffffff;
        clone(CloneType.I2E, 32w2);
    }
    @hidden table tbl_bmv2_clone_twice40 {
        actions = {
            bmv2_clone_twice40();
        }
        const default_action = bmv2_clone_twice40();
    }
    apply {
        tbl_bmv2_clone_twice40.apply();
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action bmv2_clone_twice49() {
        hdr.ethernet.clone_val = 32w0xcccccccc;
        hdr.c.setValid();
        hdr.c.pkt_len = standard_metadata.packet_length;
    }
    @hidden table tbl_bmv2_clone_twice49 {
        actions = {
            bmv2_clone_twice49();
        }
        const default_action = bmv2_clone_twice49();
    }
    apply {
        if (standard_metadata.instance_type == 32w1) {
            tbl_bmv2_clone_twice49.apply();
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
