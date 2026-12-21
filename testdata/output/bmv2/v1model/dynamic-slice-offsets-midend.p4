#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header op_t {
    bit<8> value;
    bit<8> offset;
    bit<4> slice;
    bit<4> shifted_slice;
    bit<4> int_slice;
    bit<4> pad;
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
    @hidden action dynamicsliceoffsets41() {
        mark_to_drop(sm);
    }
    @hidden action dynamicsliceoffsets43() {
        sm.egress_spec = 9w0;
    }
    @hidden action dynamicsliceoffsets45() {
        sm.egress_spec = 9w1;
    }
    @hidden action dynamicsliceoffsets47() {
        sm.egress_spec = 9w2;
    }
    @hidden action dynamicsliceoffsets49() {
        sm.egress_spec = 9w3;
    }
    @hidden action dynamicsliceoffsets51() {
        sm.egress_spec = 9w4;
    }
    @hidden action dynamicsliceoffsets53() {
        mark_to_drop(sm);
    }
    @hidden action dynamicsliceoffsets36() {
        h.op.slice = h.op.value[h.op.offset+:4];
        h.op.shifted_slice = (h.op.value << 4)[h.op.offset+:4];
        h.op.int_slice = ((int<8>)h.op.value)[h.op.offset+:4];
    }
    @hidden table tbl_dynamicsliceoffsets36 {
        actions = {
            dynamicsliceoffsets36();
        }
        const default_action = dynamicsliceoffsets36();
    }
    @hidden table tbl_dynamicsliceoffsets41 {
        actions = {
            dynamicsliceoffsets41();
        }
        const default_action = dynamicsliceoffsets41();
    }
    @hidden table tbl_dynamicsliceoffsets43 {
        actions = {
            dynamicsliceoffsets43();
        }
        const default_action = dynamicsliceoffsets43();
    }
    @hidden table tbl_dynamicsliceoffsets45 {
        actions = {
            dynamicsliceoffsets45();
        }
        const default_action = dynamicsliceoffsets45();
    }
    @hidden table tbl_dynamicsliceoffsets47 {
        actions = {
            dynamicsliceoffsets47();
        }
        const default_action = dynamicsliceoffsets47();
    }
    @hidden table tbl_dynamicsliceoffsets49 {
        actions = {
            dynamicsliceoffsets49();
        }
        const default_action = dynamicsliceoffsets49();
    }
    @hidden table tbl_dynamicsliceoffsets51 {
        actions = {
            dynamicsliceoffsets51();
        }
        const default_action = dynamicsliceoffsets51();
    }
    @hidden table tbl_dynamicsliceoffsets53 {
        actions = {
            dynamicsliceoffsets53();
        }
        const default_action = dynamicsliceoffsets53();
    }
    apply {
        tbl_dynamicsliceoffsets36.apply();
        if (h.op.value != 8w0xd6) {
            tbl_dynamicsliceoffsets41.apply();
        } else if (h.op.offset == 8w0) {
            tbl_dynamicsliceoffsets43.apply();
        } else if (h.op.offset == 8w3) {
            tbl_dynamicsliceoffsets45.apply();
        } else if (h.op.offset == 8w4) {
            tbl_dynamicsliceoffsets47.apply();
        } else if (h.op.offset == 8w5) {
            tbl_dynamicsliceoffsets49.apply();
        } else if (h.op.offset == 8w255) {
            tbl_dynamicsliceoffsets51.apply();
        } else {
            tbl_dynamicsliceoffsets53.apply();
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
