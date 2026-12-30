#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

parser ParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t smeta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control VerifyChecksumImpl(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control IngressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t smeta) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("IngressImpl.as") action_selector(HashAlgorithm.crc16, 32w128, 32w16) as_0;
    @name("IngressImpl.set_port") action set_port(@name("port") bit<9> port) {
    }
    @name("IngressImpl.forwarding") table forwarding_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_port();
            NoAction_1();
        }
        implementation = as_0;
        default_action = NoAction_1();
    }
    @hidden action action_selector_noaction_branch59() {
        smeta.egress_spec = 9w4;
    }
    @hidden action action_selector_noaction_branch60() {
        smeta.egress_spec = 9w5;
    }
    @hidden table tbl_action_selector_noaction_branch59 {
        actions = {
            action_selector_noaction_branch59();
        }
        const default_action = action_selector_noaction_branch59();
    }
    @hidden table tbl_action_selector_noaction_branch60 {
        actions = {
            action_selector_noaction_branch60();
        }
        const default_action = action_selector_noaction_branch60();
    }
    apply {
        switch (forwarding_0.apply().action_run) {
            NoAction_1: {
                tbl_action_selector_noaction_branch59.apply();
            }
            default: {
                tbl_action_selector_noaction_branch60.apply();
            }
        }
    }
}

control EgressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t smeta) {
    apply {
    }
}

control ComputeChecksumImpl(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control DeparserImpl(packet_out pkt, in headers_t hdr) {
    apply {
        pkt.emit<ethernet_t>(hdr.ethernet);
    }
}

V1Switch<headers_t, metadata_t>(ParserImpl(), VerifyChecksumImpl(), IngressImpl(), EgressImpl(), ComputeChecksumImpl(), DeparserImpl()) main;
