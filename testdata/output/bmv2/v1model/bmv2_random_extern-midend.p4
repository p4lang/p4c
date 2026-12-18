#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct meta_t {
}

struct headers_t {
    ethernet_t ethernet;
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout meta_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control ingress(inout headers_t hdr, inout meta_t meta, inout standard_metadata_t standard_metadata) {
    @name("ingress.rand_int") bit<16> rand_int_0;
    @hidden action bmv2_random_extern47() {
        mark_to_drop(standard_metadata);
    }
    @hidden action bmv2_random_extern44() {
        random<bit<16>>(rand_int_0, 16w0, 16w49151);
    }
    @hidden table tbl_bmv2_random_extern44 {
        actions = {
            bmv2_random_extern44();
        }
        const default_action = bmv2_random_extern44();
    }
    @hidden table tbl_bmv2_random_extern47 {
        actions = {
            bmv2_random_extern47();
        }
        const default_action = bmv2_random_extern47();
    }
    apply {
        tbl_bmv2_random_extern44.apply();
        if (rand_int_0 < 16w32768) {
            tbl_bmv2_random_extern47.apply();
        }
    }
}

control egress(inout headers_t hdr, inout meta_t meta, inout standard_metadata_t standard_metadata) {
    apply {
    }
}

control DeparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
}

control verifyChecksum(inout headers_t hdr, inout meta_t meta) {
    apply {
    }
}

control computeChecksum(inout headers_t hdr, inout meta_t meta) {
    apply {
    }
}

V1Switch<headers_t, meta_t>(ParserImpl(), verifyChecksum(), ingress(), egress(), computeChecksum(), DeparserImpl()) main;
