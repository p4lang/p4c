#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

struct Headers {
    ethernet_t eth_hdr;
}

struct Meta {
}

parser p(packet_in pkt, out Headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition accept;
    }
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    bool hasExited;
    @name("ingress.tmp") bit<16> tmp;
    @name("ingress.tmp_0") bool tmp_0;
    @name("ingress.tmp_1") bit<16> tmp_1;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.exit_action") action exit_action() {
        hasExited = true;
    }
    @name("ingress.tbl") table tbl_0 {
        key = {
            h.eth_hdr.src_addr: exact @name("fbgPij");
        }
        actions = {
            exit_action();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @hidden action gauntlet_exit_combination_22l46() {
        tmp_0 = true;
    }
    @hidden action gauntlet_exit_combination_22l46_0() {
        tmp_0 = false;
    }
    @hidden action gauntlet_exit_combination_22l46_1() {
        tmp_1 = 16w1;
    }
    @hidden action gauntlet_exit_combination_22l46_2() {
        tmp_1 = 16w2;
    }
    @hidden action gauntlet_exit_combination_22l46_3() {
        tmp = tmp_1;
    }
    @hidden action gauntlet_exit_combination_22l46_4() {
        tmp = 16w3;
    }
    @hidden action act() {
        hasExited = false;
    }
    @hidden action gauntlet_exit_combination_22l46_5() {
        h.eth_hdr.eth_type = tmp;
        hasExited = true;
    }
    @hidden table tbl_act {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46 {
        actions = {
            gauntlet_exit_combination_22l46();
        }
        const default_action = gauntlet_exit_combination_22l46();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_0 {
        actions = {
            gauntlet_exit_combination_22l46_0();
        }
        const default_action = gauntlet_exit_combination_22l46_0();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_1 {
        actions = {
            gauntlet_exit_combination_22l46_1();
        }
        const default_action = gauntlet_exit_combination_22l46_1();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_2 {
        actions = {
            gauntlet_exit_combination_22l46_2();
        }
        const default_action = gauntlet_exit_combination_22l46_2();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_3 {
        actions = {
            gauntlet_exit_combination_22l46_3();
        }
        const default_action = gauntlet_exit_combination_22l46_3();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_4 {
        actions = {
            gauntlet_exit_combination_22l46_4();
        }
        const default_action = gauntlet_exit_combination_22l46_4();
    }
    @hidden table tbl_gauntlet_exit_combination_22l46_5 {
        actions = {
            gauntlet_exit_combination_22l46_5();
        }
        const default_action = gauntlet_exit_combination_22l46_5();
    }
    apply {
        tbl_act.apply();
        if (h.eth_hdr.eth_type == 16w4) {
            if (tbl_0.apply().hit) {
                if (hasExited) {
                    ;
                } else {
                    tbl_gauntlet_exit_combination_22l46.apply();
                }
            } else if (hasExited) {
                ;
            } else {
                tbl_gauntlet_exit_combination_22l46_0.apply();
            }
            if (hasExited) {
                ;
            } else {
                if (tmp_0) {
                    tbl_gauntlet_exit_combination_22l46_1.apply();
                } else {
                    tbl_gauntlet_exit_combination_22l46_2.apply();
                }
                tbl_gauntlet_exit_combination_22l46_3.apply();
            }
        } else {
            tbl_gauntlet_exit_combination_22l46_4.apply();
        }
        if (hasExited) {
            ;
        } else {
            tbl_gauntlet_exit_combination_22l46_5.apply();
        }
    }
}

control vrfy(inout Headers h, inout Meta m) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
