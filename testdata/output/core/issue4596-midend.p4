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
    @name("ingress.key_0") bit<32> key_0;
    @name("ingress.tmp_0") bool tmp_0;
    @name("ingress.tmp_1") bit<48> tmp_1;
    @name("ingress.tmp_3") bool tmp_3;
    @name("ingress.tmp_4") bit<48> tmp_4;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
    }
    @name("ingress.set_dst") action set_dst(@name("dstAddr") bit<48> dstAddr_1) {
        hdr.ethernet.dstAddr = dstAddr_1;
    }
    @name("ingress.set_port") action set_port(@name("port") bit<9> port) {
        sm.egress_spec = port;
    }
    @name("ingress.set_port") action set_port_1(@name("port") bit<9> port_1) {
        sm.egress_spec = port_1;
    }
    @name("ingress.tb1") table tb1_0 {
        key = {
            hdr.ethernet.etherType: exact @name("hdr.ethernet.etherType");
        }
        actions = {
            set_dst();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @name("ingress.tb2") table tb2_0 {
        key = {
            hdr.ethernet.srcAddr: exact @name("hdr.ethernet.srcAddr");
        }
        actions = {
            set_port();
            @defaultonly NoAction_2();
        }
        default_action = NoAction_2();
    }
    @name("ingress.tb") table tb_0 {
        key = {
            key_0: exact @name("abc");
        }
        actions = {
            set_port_1();
            @defaultonly NoAction_3();
        }
        default_action = NoAction_3();
    }
    @hidden action issue4596l70() {
        tmp_0 = true;
    }
    @hidden action issue4596l70_0() {
        tmp_0 = false;
    }
    @hidden action issue4596l70_1() {
        tmp_1 = hdr.ethernet.dstAddr;
    }
    @hidden action issue4596l70_2() {
        tmp_1 = 48w1;
    }
    @hidden action issue4596l71() {
        tmp_3 = true;
    }
    @hidden action issue4596l71_0() {
        tmp_3 = false;
    }
    @hidden action issue4596l71_1() {
        tmp_4 = hdr.ethernet.srcAddr;
    }
    @hidden action issue4596l71_2() {
        tmp_4 = 48w1;
    }
    @hidden action issue4596l70_3() {
        key_0 = tmp_1[31:0] ^ tmp_4[31:0];
    }
    @hidden table tbl_issue4596l70 {
        actions = {
            issue4596l70();
        }
        const default_action = issue4596l70();
    }
    @hidden table tbl_issue4596l70_0 {
        actions = {
            issue4596l70_0();
        }
        const default_action = issue4596l70_0();
    }
    @hidden table tbl_issue4596l70_1 {
        actions = {
            issue4596l70_1();
        }
        const default_action = issue4596l70_1();
    }
    @hidden table tbl_issue4596l70_2 {
        actions = {
            issue4596l70_2();
        }
        const default_action = issue4596l70_2();
    }
    @hidden table tbl_issue4596l71 {
        actions = {
            issue4596l71();
        }
        const default_action = issue4596l71();
    }
    @hidden table tbl_issue4596l71_0 {
        actions = {
            issue4596l71_0();
        }
        const default_action = issue4596l71_0();
    }
    @hidden table tbl_issue4596l71_1 {
        actions = {
            issue4596l71_1();
        }
        const default_action = issue4596l71_1();
    }
    @hidden table tbl_issue4596l71_2 {
        actions = {
            issue4596l71_2();
        }
        const default_action = issue4596l71_2();
    }
    @hidden table tbl_issue4596l70_3 {
        actions = {
            issue4596l70_3();
        }
        const default_action = issue4596l70_3();
    }
    apply {
        if (tb1_0.apply().hit) {
            tbl_issue4596l70.apply();
        } else {
            tbl_issue4596l70_0.apply();
        }
        if (tmp_0) {
            tbl_issue4596l70_1.apply();
        } else {
            tbl_issue4596l70_2.apply();
        }
        if (tb2_0.apply().hit) {
            tbl_issue4596l71.apply();
        } else {
            tbl_issue4596l71_0.apply();
        }
        if (tmp_3) {
            tbl_issue4596l71_1.apply();
        } else {
            tbl_issue4596l71_2.apply();
        }
        tbl_issue4596l70_3.apply();
        tb_0.apply();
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
