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
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @name("IngressImpl.first_hit") action first_hit() {
        hdr.h.result = 8w1;
    }
    @name("IngressImpl.second_hit") action second_hit() {
        hdr.h.result = 8w2;
    }
    @name("IngressImpl.all_hit") action all_hit() {
        hdr.h.result = 8w3;
    }
    @name("IngressImpl.finish") action finish() {
        hdr.h.result = hdr.h.result + 8w4;
        sm.egress_spec = 9w1;
    }
    @name("IngressImpl.first") table first_0 {
        key = {
            hdr.h.first: exact @name("hdr.h.first");
        }
        actions = {
            first_hit();
            NoAction_1();
        }
        const entries = {
                        8w1 : first_hit();
        }
        default_action = NoAction_1();
    }
    @name("IngressImpl.second") table second_0 {
        key = {
            hdr.h.second: exact @name("hdr.h.second");
        }
        actions = {
            second_hit();
            NoAction_2();
        }
        const entries = {
                        8w1 : second_hit();
        }
        default_action = NoAction_2();
    }
    @hidden table tbl_all_hit {
        actions = {
            all_hit();
        }
        const default_action = all_hit();
    }
    @hidden table tbl_finish {
        actions = {
            finish();
        }
        const default_action = finish();
    }
    apply {
        if (first_0.apply().hit) {
            if (second_0.apply().hit) {
                tbl_all_hit.apply();
            }
        }
        tbl_finish.apply();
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
