#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header probe_t {
    bit<8> mode;
    bit<8> a;
    bit<8> b;
    bit<8> result;
}

struct headers_t {
    probe_t probe;
}

struct metadata_t {
    bit<8> result;
}

parser ParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    state start {
        packet.extract<probe_t>(hdr.probe);
        meta.result = 8w0;
        transition select(hdr.probe.mode) {
            8w0: no_default;
            8w1: explicit_default;
            8w2: wildcard_tuple;
            8w3: partial_wildcard;
            8w4: zero_mask;
            8w5: exhaustive;
            default: accept;
        }
    }
    state no_default {
        transition select(hdr.probe.a) {
            8w1: mark10;
            default: noMatch;
        }
    }
    state explicit_default {
        transition select(hdr.probe.a) {
            8w1: mark20;
            default: mark21;
        }
    }
    state wildcard_tuple {
        transition select(hdr.probe.a, hdr.probe.b) {
            (8w1, 8w2): mark30;
            (default, default): mark31;
            (8w3, 8w4): mark32;
            default: noMatch;
        }
    }
    state partial_wildcard {
        transition select(hdr.probe.a, hdr.probe.b) {
            (8w1, default): mark40;
            (default, 8w2): mark41;
            default: mark42;
        }
    }
    state zero_mask {
        transition select(hdr.probe.a) {
            8w0 &&& 8w0: mark50;
            8w1: mark51;
            default: noMatch;
        }
    }
    state exhaustive {
        transition select(hdr.probe.a[0:0]) {
            1w0: mark60;
            1w1: mark61;
            default: noMatch;
        }
    }
    state mark10 {
        meta.result = 8w0x10;
        transition accept;
    }
    state mark20 {
        meta.result = 8w0x20;
        transition accept;
    }
    state mark21 {
        meta.result = 8w0x21;
        transition accept;
    }
    state mark30 {
        meta.result = 8w0x30;
        transition accept;
    }
    state mark31 {
        meta.result = 8w0x31;
        transition accept;
    }
    state mark32 {
        meta.result = 8w0x32;
        transition accept;
    }
    state mark40 {
        meta.result = 8w0x40;
        transition accept;
    }
    state mark41 {
        meta.result = 8w0x41;
        transition accept;
    }
    state mark42 {
        meta.result = 8w0x42;
        transition accept;
    }
    state mark50 {
        meta.result = 8w0x50;
        transition accept;
    }
    state mark51 {
        meta.result = 8w0x51;
        transition accept;
    }
    state mark60 {
        meta.result = 8w0x60;
        transition accept;
    }
    state mark61 {
        meta.result = 8w0x61;
        transition accept;
    }
    state noMatch {
        verify(false, error.NoMatch);
        transition reject;
    }
}

control MyVerifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control MyIngress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    @hidden action parserselectnomatchbmv2l89() {
        hdr.probe.result = 8w0xe1;
    }
    @hidden action parserselectnomatchbmv2l91() {
        hdr.probe.result = meta.result;
    }
    @hidden action parserselectnomatchbmv2l93() {
        hdr.probe.result = 8w0xee;
    }
    @hidden action parserselectnomatchbmv2l87() {
        standard_metadata.egress_spec = 9w0;
    }
    @hidden table tbl_parserselectnomatchbmv2l87 {
        actions = {
            parserselectnomatchbmv2l87();
        }
        const default_action = parserselectnomatchbmv2l87();
    }
    @hidden table tbl_parserselectnomatchbmv2l89 {
        actions = {
            parserselectnomatchbmv2l89();
        }
        const default_action = parserselectnomatchbmv2l89();
    }
    @hidden table tbl_parserselectnomatchbmv2l91 {
        actions = {
            parserselectnomatchbmv2l91();
        }
        const default_action = parserselectnomatchbmv2l91();
    }
    @hidden table tbl_parserselectnomatchbmv2l93 {
        actions = {
            parserselectnomatchbmv2l93();
        }
        const default_action = parserselectnomatchbmv2l93();
    }
    apply {
        tbl_parserselectnomatchbmv2l87.apply();
        if (standard_metadata.parser_error == error.NoMatch) {
            tbl_parserselectnomatchbmv2l89.apply();
        } else if (standard_metadata.parser_error == error.NoError) {
            tbl_parserselectnomatchbmv2l91.apply();
        } else {
            tbl_parserselectnomatchbmv2l93.apply();
        }
    }
}

control MyEgress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t standard_metadata) {
    apply {
    }
}

control MyComputeChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control MyDeparser(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<probe_t>(hdr.probe);
    }
}

V1Switch<headers_t, metadata_t>(ParserImpl(), MyVerifyChecksum(), MyIngress(), MyEgress(), MyComputeChecksum(), MyDeparser()) main;
