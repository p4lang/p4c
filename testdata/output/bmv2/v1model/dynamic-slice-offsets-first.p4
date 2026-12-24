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
    apply {
        h.op.slice = h.op.value[h.op.offset+:4];
        h.op.shifted_slice = (h.op.value << 4)[h.op.offset+:4];
        h.op.int_slice = ((int<8>)h.op.value)[h.op.offset+:4];
        h.op.wide_slice = h.op.wide[h.op.offset+:8];
        h.op.full_slice = h.op.value[h.op.offset+:8];
        if (h.op.value != 8w0xd6 || h.op.wide != 16w0xd6a5) {
            mark_to_drop(sm);
        } else if (h.op.offset == 8w0) {
            sm.egress_spec = 9w0;
        } else if (h.op.offset == 8w3) {
            sm.egress_spec = 9w1;
        } else if (h.op.offset == 8w4) {
            sm.egress_spec = 9w2;
        } else if (h.op.offset == 8w5) {
            sm.egress_spec = 9w3;
        } else if (h.op.offset == 8w255) {
            sm.egress_spec = 9w4;
        } else {
            mark_to_drop(sm);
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
