#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header test_t {
    bit<8> first;
    bit<8> second;
    bit<8> result;
}

struct headers_t {
    test_t h;
}

struct metadata_t {
}

parser ParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    state start {
        pkt.extract<test_t>(hdr.h);
        transition accept;
    }
}

control Verify(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control IngressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    action first_hit() {
        hdr.h.result = 8w1;
    }
    action second_hit() {
        hdr.h.result = 8w2;
    }
    action all_hit() {
        hdr.h.result = 8w3;
    }
    action finish() {
        hdr.h.result = hdr.h.result + 8w4;
        sm.egress_spec = 9w1;
    }
    table first {
        key = {
            hdr.h.first: exact @name("hdr.h.first");
        }
        actions = {
            first_hit();
            NoAction();
        }
        const entries = {
                        8w1 : first_hit();
        }
        default_action = NoAction();
    }
    table second {
        key = {
            hdr.h.second: exact @name("hdr.h.second");
        }
        actions = {
            second_hit();
            NoAction();
        }
        const entries = {
                        8w1 : second_hit();
        }
        default_action = NoAction();
    }
    apply {
        if (first.apply().hit) {
            if (second.apply().hit) {
                all_hit();
            }
        }
        finish();
    }
}

control EgressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t sm) {
    apply {
    }
}

control Compute(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control DeparserImpl(packet_out pkt, in headers_t hdr) {
    apply {
        pkt.emit<test_t>(hdr.h);
    }
}

V1Switch<headers_t, metadata_t>(ParserImpl(), Verify(), IngressImpl(), EgressImpl(), Compute(), DeparserImpl()) main;
