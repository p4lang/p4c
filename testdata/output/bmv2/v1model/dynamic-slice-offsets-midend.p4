#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header op_t {
    bit<8>  value;
    bit<8>  offset;
    bit<4>  slice;
    bit<4>  shifted_slice;
    bit<4>  int_slice;
    bit<4>  pad;
    bit<16> wide;
    bit<8>  wide_slice;
    bit<8>  full_slice;
}

struct headers_t {
    op_t op;
}

struct metadata_t {
}

parser p(packet_in pkt, out headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<op_t>(h.op);
        transition accept;
    }
}

control vrfy(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control ingress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    @hidden action dynamicsliceoffsets46() {
        mark_to_drop(sm);
    }
    @hidden action dynamicsliceoffsets48() {
        sm.egress_spec = 9w0;
    }
    @hidden action dynamicsliceoffsets50() {
        sm.egress_spec = 9w1;
    }
    @hidden action dynamicsliceoffsets52() {
        sm.egress_spec = 9w2;
    }
    @hidden action dynamicsliceoffsets54() {
        sm.egress_spec = 9w3;
    }
    @hidden action dynamicsliceoffsets56() {
        sm.egress_spec = 9w4;
    }
    @hidden action dynamicsliceoffsets58() {
        mark_to_drop(sm);
    }
    @hidden action dynamicsliceoffsets39() {
        h.op.slice = h.op.value[h.op.offset+:4];
        h.op.shifted_slice = (h.op.value << 4)[h.op.offset+:4];
        h.op.int_slice = ((int<8>)h.op.value)[h.op.offset+:4];
        h.op.wide_slice = h.op.wide[h.op.offset+:8];
        h.op.full_slice = h.op.value[h.op.offset+:8];
    }
    @hidden table tbl_dynamicsliceoffsets39 {
        actions = {
            dynamicsliceoffsets39();
        }
        const default_action = dynamicsliceoffsets39();
    }
    @hidden table tbl_dynamicsliceoffsets46 {
        actions = {
            dynamicsliceoffsets46();
        }
        const default_action = dynamicsliceoffsets46();
    }
    @hidden table tbl_dynamicsliceoffsets48 {
        actions = {
            dynamicsliceoffsets48();
        }
        const default_action = dynamicsliceoffsets48();
    }
    @hidden table tbl_dynamicsliceoffsets50 {
        actions = {
            dynamicsliceoffsets50();
        }
        const default_action = dynamicsliceoffsets50();
    }
    @hidden table tbl_dynamicsliceoffsets52 {
        actions = {
            dynamicsliceoffsets52();
        }
        const default_action = dynamicsliceoffsets52();
    }
    @hidden table tbl_dynamicsliceoffsets54 {
        actions = {
            dynamicsliceoffsets54();
        }
        const default_action = dynamicsliceoffsets54();
    }
    @hidden table tbl_dynamicsliceoffsets56 {
        actions = {
            dynamicsliceoffsets56();
        }
        const default_action = dynamicsliceoffsets56();
    }
    @hidden table tbl_dynamicsliceoffsets58 {
        actions = {
            dynamicsliceoffsets58();
        }
        const default_action = dynamicsliceoffsets58();
    }
    apply {
        tbl_dynamicsliceoffsets39.apply();
        if (h.op.value != 8w0xd6 || h.op.wide != 16w0xd6a5) {
            tbl_dynamicsliceoffsets46.apply();
        } else if (h.op.offset == 8w0) {
            tbl_dynamicsliceoffsets48.apply();
        } else if (h.op.offset == 8w3) {
            tbl_dynamicsliceoffsets50.apply();
        } else if (h.op.offset == 8w4) {
            tbl_dynamicsliceoffsets52.apply();
        } else if (h.op.offset == 8w5) {
            tbl_dynamicsliceoffsets54.apply();
        } else if (h.op.offset == 8w255) {
            tbl_dynamicsliceoffsets56.apply();
        } else {
            tbl_dynamicsliceoffsets58.apply();
        }
    }
}

control egress(inout headers_t h, inout metadata_t m, inout standard_metadata_t sm) {
    apply {
    }
}

control update(inout headers_t h, inout metadata_t m) {
    apply {
    }
}

control deparser(packet_out pkt, in headers_t h) {
    apply {
        pkt.emit<op_t>(h.op);
    }
}

V1Switch<headers_t, metadata_t>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
