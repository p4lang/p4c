#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct eth_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

bit<32> fun(in eth_t var) {
    return var.dstAddr[31:0] ^ var.srcAddr[31:0];
}
parser p(packet_in pkt, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control vc(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    action set_dst(bit<48> dstAddr) {
        hdr.ethernet.dstAddr = dstAddr;
    }
    action set_port(bit<9> port) {
        sm.egress_spec = port;
    }
    table tb1 {
        key = {
            hdr.ethernet.etherType: exact @name("hdr.ethernet.etherType");
        }
        actions = {
            set_dst();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb2 {
        key = {
            hdr.ethernet.srcAddr: exact @name("hdr.ethernet.srcAddr");
        }
        actions = {
            set_port();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb {
        key = {
            fun((eth_t){dstAddr = (tb1.apply().hit ? hdr.ethernet.dstAddr : 48w1),srcAddr = (tb2.apply().hit ? hdr.ethernet.srcAddr : 48w1)}): exact @name("abc");
        }
        actions = {
            set_port();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        tb.apply();
    }
}

control eg(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    apply {
    }
}

control cc(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control dp(packet_out pkt, in headers_t hdr) {
    apply {
        pkt.emit<ethernet_t>(hdr.ethernet);
    }
}

V1Switch<headers_t, metadata_t>(p(), vc(), ingress(), eg(), cc(), dp()) main;
