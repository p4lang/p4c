#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header custom_var_len_t {
    varbit<16> options;
}

struct headers_t {
    ethernet_t       ethernet;
    custom_var_len_t custom_var_len;
}

struct metadata_t {
}

parser parserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t stdmeta) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        packet.extract<custom_var_len_t>(hdr.custom_var_len, (bit<32>)hdr.ethernet.etherType[7:0]);
        transition accept;
    }
}

control verifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control ingressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t stdmeta) {
    @name("ingressImpl.error_as_int") bit<8> error_as_int_0;
    @hidden action testparserinvalidargumenterror59() {
        error_as_int_0 = 8w0;
    }
    @hidden action testparserinvalidargumenterror61() {
        error_as_int_0 = 8w1;
    }
    @hidden action testparserinvalidargumenterror63() {
        error_as_int_0 = 8w2;
    }
    @hidden action testparserinvalidargumenterror65() {
        error_as_int_0 = 8w3;
    }
    @hidden action testparserinvalidargumenterror67() {
        error_as_int_0 = 8w4;
    }
    @hidden action testparserinvalidargumenterror69() {
        error_as_int_0 = 8w5;
    }
    @hidden action testparserinvalidargumenterror71() {
        error_as_int_0 = 8w6;
    }
    @hidden action testparserinvalidargumenterror76() {
        error_as_int_0 = 8w7;
    }
    @hidden action testparserinvalidargumenterror57() {
        stdmeta.egress_spec = 9w1;
    }
    @hidden action testparserinvalidargumenterror78() {
        hdr.ethernet.dstAddr[7:0] = error_as_int_0;
    }
    @hidden table tbl_testparserinvalidargumenterror57 {
        actions = {
            testparserinvalidargumenterror57();
        }
        const default_action = testparserinvalidargumenterror57();
    }
    @hidden table tbl_testparserinvalidargumenterror59 {
        actions = {
            testparserinvalidargumenterror59();
        }
        const default_action = testparserinvalidargumenterror59();
    }
    @hidden table tbl_testparserinvalidargumenterror61 {
        actions = {
            testparserinvalidargumenterror61();
        }
        const default_action = testparserinvalidargumenterror61();
    }
    @hidden table tbl_testparserinvalidargumenterror63 {
        actions = {
            testparserinvalidargumenterror63();
        }
        const default_action = testparserinvalidargumenterror63();
    }
    @hidden table tbl_testparserinvalidargumenterror65 {
        actions = {
            testparserinvalidargumenterror65();
        }
        const default_action = testparserinvalidargumenterror65();
    }
    @hidden table tbl_testparserinvalidargumenterror67 {
        actions = {
            testparserinvalidargumenterror67();
        }
        const default_action = testparserinvalidargumenterror67();
    }
    @hidden table tbl_testparserinvalidargumenterror69 {
        actions = {
            testparserinvalidargumenterror69();
        }
        const default_action = testparserinvalidargumenterror69();
    }
    @hidden table tbl_testparserinvalidargumenterror71 {
        actions = {
            testparserinvalidargumenterror71();
        }
        const default_action = testparserinvalidargumenterror71();
    }
    @hidden table tbl_testparserinvalidargumenterror76 {
        actions = {
            testparserinvalidargumenterror76();
        }
        const default_action = testparserinvalidargumenterror76();
    }
    @hidden table tbl_testparserinvalidargumenterror78 {
        actions = {
            testparserinvalidargumenterror78();
        }
        const default_action = testparserinvalidargumenterror78();
    }
    apply {
        tbl_testparserinvalidargumenterror57.apply();
        if (stdmeta.parser_error == error.NoError) {
            tbl_testparserinvalidargumenterror59.apply();
        } else if (stdmeta.parser_error == error.PacketTooShort) {
            tbl_testparserinvalidargumenterror61.apply();
        } else if (stdmeta.parser_error == error.NoMatch) {
            tbl_testparserinvalidargumenterror63.apply();
        } else if (stdmeta.parser_error == error.StackOutOfBounds) {
            tbl_testparserinvalidargumenterror65.apply();
        } else if (stdmeta.parser_error == error.HeaderTooShort) {
            tbl_testparserinvalidargumenterror67.apply();
        } else if (stdmeta.parser_error == error.ParserTimeout) {
            tbl_testparserinvalidargumenterror69.apply();
        } else if (stdmeta.parser_error == error.ParserInvalidArgument) {
            tbl_testparserinvalidargumenterror71.apply();
        } else {
            tbl_testparserinvalidargumenterror76.apply();
        }
        tbl_testparserinvalidargumenterror78.apply();
    }
}

control egressImpl(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t stdmeta) {
    apply {
    }
}

control updateChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control deparserImpl(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
}

V1Switch<headers_t, metadata_t>(parserImpl(), verifyChecksum(), ingressImpl(), egressImpl(), updateChecksum(), deparserImpl()) main;
