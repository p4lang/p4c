#include <core.p4>
#include <ebpf_model.p4>

header Ethernet_h {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header IPv4_h {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3>  flags;
    bit<13> fragOffset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

struct Headers_t {
    Ethernet_h ethernet;
    IPv4_h     ipv4;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<Ethernet_h>(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            16w0x800: ip;
            default: reject;
        }
    }
    state ip {
        p.extract<IPv4_h>(headers.ipv4);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @name("pipe.sum") bit<32> sum_0;
    bool breakFlag;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("pipe.Reject") action Reject() {
    }
    @name("pipe.Check_src_ip") table Check_src_ip_0 {
        key = {
            headers.ipv4.srcAddr: exact @name("headers.ipv4.srcAddr");
        }
        actions = {
            Reject();
            NoAction_1();
        }
        implementation = hash_table(32w1024);
        const default_action = NoAction_1();
    }
    @hidden action forloopbreakswitch48() {
        sum_0 = 32w1;
    }
    @hidden action act() {
        breakFlag = true;
    }
    @hidden action act_0() {
        breakFlag = false;
    }
    @hidden action forloopbreakswitch51() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloopbreakswitch48_0() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action act_1() {
        breakFlag = true;
    }
    @hidden action forloopbreakswitch51_0() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloopbreakswitch48_1() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action act_2() {
        breakFlag = true;
    }
    @hidden action forloopbreakswitch51_1() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloopbreakswitch45() {
        sum_0 = 32w0;
    }
    @hidden action forloopbreakswitch53() {
        pass = sum_0 == 32w0;
    }
    @hidden action forloopbreakswitch55() {
        pass = false;
    }
    @hidden table tbl_forloopbreakswitch45 {
        actions = {
            forloopbreakswitch45();
        }
        const default_action = forloopbreakswitch45();
    }
    @hidden table tbl_act {
        actions = {
            act_0();
        }
        const default_action = act_0();
    }
    @hidden table tbl_forloopbreakswitch48 {
        actions = {
            forloopbreakswitch48();
        }
        const default_action = forloopbreakswitch48();
    }
    @hidden table tbl_act_0 {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_forloopbreakswitch51 {
        actions = {
            forloopbreakswitch51();
        }
        const default_action = forloopbreakswitch51();
    }
    @hidden table tbl_forloopbreakswitch48_0 {
        actions = {
            forloopbreakswitch48_0();
        }
        const default_action = forloopbreakswitch48_0();
    }
    @hidden table tbl_act_1 {
        actions = {
            act_1();
        }
        const default_action = act_1();
    }
    @hidden table tbl_forloopbreakswitch51_0 {
        actions = {
            forloopbreakswitch51_0();
        }
        const default_action = forloopbreakswitch51_0();
    }
    @hidden table tbl_forloopbreakswitch48_1 {
        actions = {
            forloopbreakswitch48_1();
        }
        const default_action = forloopbreakswitch48_1();
    }
    @hidden table tbl_act_2 {
        actions = {
            act_2();
        }
        const default_action = act_2();
    }
    @hidden table tbl_forloopbreakswitch51_1 {
        actions = {
            forloopbreakswitch51_1();
        }
        const default_action = forloopbreakswitch51_1();
    }
    @hidden table tbl_forloopbreakswitch53 {
        actions = {
            forloopbreakswitch53();
        }
        const default_action = forloopbreakswitch53();
    }
    @hidden table tbl_forloopbreakswitch55 {
        actions = {
            forloopbreakswitch55();
        }
        const default_action = forloopbreakswitch55();
    }
    apply {
        if (headers.ipv4.isValid()) {
            tbl_forloopbreakswitch45.apply();
            tbl_act.apply();
            switch (Check_src_ip_0.apply().action_run) {
                Reject: {
                    tbl_forloopbreakswitch48.apply();
                }
                NoAction_1: {
                    tbl_act_0.apply();
                }
            }
            if (breakFlag) {
                ;
            } else {
                tbl_forloopbreakswitch51.apply();
            }
            if (breakFlag) {
                ;
            } else {
                switch (Check_src_ip_0.apply().action_run) {
                    Reject: {
                        tbl_forloopbreakswitch48_0.apply();
                    }
                    NoAction_1: {
                        tbl_act_1.apply();
                    }
                }
                if (breakFlag) {
                    ;
                } else {
                    tbl_forloopbreakswitch51_0.apply();
                }
                if (breakFlag) {
                    ;
                } else {
                    switch (Check_src_ip_0.apply().action_run) {
                        Reject: {
                            tbl_forloopbreakswitch48_1.apply();
                        }
                        NoAction_1: {
                            tbl_act_2.apply();
                        }
                    }
                    if (breakFlag) {
                        ;
                    } else {
                        tbl_forloopbreakswitch51_1.apply();
                    }
                }
            }
            tbl_forloopbreakswitch53.apply();
        } else {
            tbl_forloopbreakswitch55.apply();
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
