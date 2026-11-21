#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<8> a;
    bit<8> b;
    bool   c;
    bit<7> pad;
}

struct Headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
}

parser p(packet_in pkt, out Headers h, inout Meta meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<ethernet_t>(h.eth_hdr);
        pkt.extract<H>(h.h);
        transition accept;
    }
}

control vrfy(inout Headers h, inout Meta meta) {
    apply {
    }
}

struct tuple_0 {
    bit<8> f0;
}

struct tuple_1 {
    bit<8> f0;
}

struct tuple_2 {
    bool f0;
}

struct tuple_3 {
    bit<8> f0;
    bit<8> f1;
}

control ingress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    @hidden action bmv2_log_msg46() {
        h.h.a = 8w12;
        h.h.b = 8w16;
        h.h.c = true;
        log_msg("Test message 1");
        log_msg<tuple_0>("Test message 2. h.h.a ={}", (tuple_0){f0 = 8w12});
        log_msg<tuple_1>("Test message 2. h.h.a ={}", (tuple_1){f0 = 8w12});
        log_msg<tuple_2>("Test message 3. h.h.c ={}", (tuple_2){f0 = true});
        log_msg<tuple_3>("Test message 4. h.h.a = {} , h.h.b = {} ", (tuple_3){f0 = 8w12,f1 = 8w16});
    }
    @hidden table tbl_bmv2_log_msg46 {
        actions = {
            bmv2_log_msg46();
        }
        const default_action = bmv2_log_msg46();
    }
    apply {
        tbl_bmv2_log_msg46.apply();
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t s) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h);
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
