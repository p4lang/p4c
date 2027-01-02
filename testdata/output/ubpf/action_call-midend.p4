#include <core.p4>
#include <ubpf_model.p4>

header Wide_t {
    bit<128> value;
    bit<8>   low8;
}

struct Headers_t {
    Wide_t wide;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<Wide_t>(headers.wide);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    bool hasExited;
    @name("pipe.RejectConditional") action RejectConditional(@name("condition") bit<1> condition) {
    }
    @name("pipe.act_return") action act_return() {
        mark_to_pass();
    }
    @name("pipe.act_exit") action act_exit() {
        mark_to_pass();
        hasExited = true;
    }
    @name("pipe.tbl_a") table tbl_a_0 {
        actions = {
            RejectConditional();
            act_return();
            act_exit();
        }
        default_action = RejectConditional(1w0);
    }
    @name("pipe.check_wide") action check_wide(@name("expected") bit<128> expected) {
        if (headers.wide.value[63:0] == expected[63:0] && (bit<0>)expected == 0) {
            headers.wide.low8 = (bit<8>)expected;
        }
    }
    @name("pipe.tbl_wide") table tbl_wide_0 {
        actions = {
            check_wide();
        }
        default_action = check_wide(128w0x112233445566778899aabbccddeeff42);
    }
    @hidden action act() {
        hasExited = false;
    }
    @hidden action action_call76() {
        hasExited = true;
    }
    @hidden table tbl_act {
        actions = {
            act();
        }
        const default_action = act();
    }
    @hidden table tbl_action_call76 {
        actions = {
            action_call76();
        }
        const default_action = action_call76();
    }
    apply {
        tbl_act.apply();
        tbl_wide_0.apply();
        tbl_a_0.apply();
        if (hasExited) {
            ;
        } else {
            tbl_action_call76.apply();
        }
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action action_call83() {
        packet.emit<Wide_t>(headers.wide);
    }
    @hidden table tbl_action_call83 {
        actions = {
            action_call83();
        }
        const default_action = action_call83();
    }
    apply {
        tbl_action_call83.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
