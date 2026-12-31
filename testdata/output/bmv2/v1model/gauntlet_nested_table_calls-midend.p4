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
    @name("ingress.tmp") bool tmp;
    @name("ingress.tmp_0") bit<16> tmp_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.exit_action") action exit_action() {
        hasExited = true;
    }
    @name("ingress.exit_table") table exit_table_0 {
        key = {
            h.eth_hdr.eth_type: exact @name("key");
        }
        actions = {
            exit_action();
            @defaultonly NoAction_1();
        }
        default_action = NoAction_1();
    }
    @hidden action gauntlet_nested_table_calls50() {
        tmp = true;
    }
    @hidden action gauntlet_nested_table_calls50_0() {
        tmp = false;
    }
    @hidden action act() {
        hasExited = false;
    }
    @hidden action gauntlet_nested_table_calls50_1() {
        tmp_0 = 16w1;
    }
    @hidden action gauntlet_nested_table_calls50_2() {
        tmp_0 = 16w2;
    }
    @hidden action gauntlet_nested_table_calls50_3() {
        h.eth_hdr.eth_type = tmp_0;
    }
    @hidden table tbl_act {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_gauntlet_nested_table_calls50 {
        actions = {
            gauntlet_nested_table_calls50();
        }
        const default_action = gauntlet_nested_table_calls50();
    }
    @hidden table tbl_gauntlet_nested_table_calls50_0 {
        actions = {
            gauntlet_nested_table_calls50_0();
        }
        const default_action = gauntlet_nested_table_calls50_0();
    }
    @hidden table tbl_gauntlet_nested_table_calls50_1 {
        actions = {
            gauntlet_nested_table_calls50_1();
        }
        const default_action = gauntlet_nested_table_calls50_1();
    }
    @hidden table tbl_gauntlet_nested_table_calls50_2 {
        actions = {
            gauntlet_nested_table_calls50_2();
        }
        const default_action = gauntlet_nested_table_calls50_2();
    }
    @hidden table tbl_gauntlet_nested_table_calls50_3 {
        actions = {
            gauntlet_nested_table_calls50_3();
        }
        const default_action = gauntlet_nested_table_calls50_3();
    }
    apply {
        tbl_act.apply();
        if (exit_table_0.apply().hit) {
            if (hasExited) {
                ;
            } else {
                tbl_gauntlet_nested_table_calls50.apply();
            }
        } else if (hasExited) {
            ;
        } else {
            tbl_gauntlet_nested_table_calls50_0.apply();
        }
        if (hasExited) {
            ;
        } else {
            if (tmp) {
                tbl_gauntlet_nested_table_calls50_1.apply();
            } else {
                tbl_gauntlet_nested_table_calls50_2.apply();
            }
            tbl_gauntlet_nested_table_calls50_3.apply();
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
