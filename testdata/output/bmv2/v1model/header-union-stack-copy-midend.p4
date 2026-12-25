#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> value;
}

header_union U {
    H first;
    H second;
}

struct Headers {
    H    tag;
    U[2] src;
    U[2] dst;
}

struct Metadata {
}

parser Parse(packet_in pkt, out Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    @name("Parse.parsed") U[2] parsed_0;
    state start {
        parsed_0[0].first.setInvalid();
        parsed_0[0].second.setInvalid();
        parsed_0[1].first.setInvalid();
        parsed_0[1].second.setInvalid();
        pkt.extract<H>(hdr.tag);
        transition select(hdr.tag.value) {
            8w0: first;
            8w1: second;
            default: copy;
        }
    }
    state first {
        pkt.extract<H>(parsed_0[0].first);
        transition copy;
    }
    state second {
        pkt.extract<H>(parsed_0[1].second);
        transition copy;
    }
    state copy {
        hdr.src[0] = parsed_0[0];
        hdr.src[1] = parsed_0[1];
        transition accept;
    }
}

control Verify(inout Headers hdr, inout Metadata meta) {
    apply {
    }
}

control Update(inout Headers hdr, inout Metadata meta) {
    apply {
    }
}

control TestEgress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
    }
}

control TestIngress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    bit<1> hsiVar;
    U hsVar;
    @name("TestIngress.copies") U[2] copies_0;
    @hidden action headerunionstackcopy50() {
        hdr.dst[1w0] = copies_0[1w0];
    }
    @hidden action headerunionstackcopy50_0() {
        hdr.dst[1w0] = copies_0[1w1];
    }
    @hidden action headerunionstackcopy50_1() {
        hdr.dst[1w0] = hsVar;
    }
    @hidden action headerunionstackcopy50_2() {
        hsiVar = hdr.tag.value[0:0];
    }
    @hidden action headerunionstackcopy50_3() {
        hdr.dst[1w1] = copies_0[1w0];
    }
    @hidden action headerunionstackcopy50_4() {
        hdr.dst[1w1] = copies_0[1w1];
    }
    @hidden action headerunionstackcopy50_5() {
        hdr.dst[1w1] = hsVar;
    }
    @hidden action headerunionstackcopy50_6() {
        hsiVar = hdr.tag.value[0:0];
    }
    @hidden action headerunionstackcopy45() {
        copies_0[0].first.setInvalid();
        copies_0[0].second.setInvalid();
        copies_0[1].first.setInvalid();
        copies_0[1].second.setInvalid();
        copies_0[0] = hdr.src[0];
        copies_0[1] = hdr.src[1];
        hsiVar = hdr.tag.value[0:0];
    }
    @hidden action headerunionstackcopy51() {
        sm.egress_spec = 9w1;
    }
    @hidden table tbl_headerunionstackcopy45 {
        actions = {
            headerunionstackcopy45();
        }
        const default_action = headerunionstackcopy45();
    }
    @hidden table tbl_headerunionstackcopy50 {
        actions = {
            headerunionstackcopy50_2();
        }
        const default_action = headerunionstackcopy50_2();
    }
    @hidden table tbl_headerunionstackcopy50_0 {
        actions = {
            headerunionstackcopy50();
        }
        const default_action = headerunionstackcopy50();
    }
    @hidden table tbl_headerunionstackcopy50_1 {
        actions = {
            headerunionstackcopy50_0();
        }
        const default_action = headerunionstackcopy50_0();
    }
    @hidden table tbl_headerunionstackcopy50_2 {
        actions = {
            headerunionstackcopy50_1();
        }
        const default_action = headerunionstackcopy50_1();
    }
    @hidden table tbl_headerunionstackcopy50_3 {
        actions = {
            headerunionstackcopy50_6();
        }
        const default_action = headerunionstackcopy50_6();
    }
    @hidden table tbl_headerunionstackcopy50_4 {
        actions = {
            headerunionstackcopy50_3();
        }
        const default_action = headerunionstackcopy50_3();
    }
    @hidden table tbl_headerunionstackcopy50_5 {
        actions = {
            headerunionstackcopy50_4();
        }
        const default_action = headerunionstackcopy50_4();
    }
    @hidden table tbl_headerunionstackcopy50_6 {
        actions = {
            headerunionstackcopy50_5();
        }
        const default_action = headerunionstackcopy50_5();
    }
    @hidden table tbl_headerunionstackcopy51 {
        actions = {
            headerunionstackcopy51();
        }
        const default_action = headerunionstackcopy51();
    }
    apply {
        tbl_headerunionstackcopy45.apply();
        if (hsiVar == 1w0) {
            tbl_headerunionstackcopy50.apply();
            if (hsiVar == 1w0) {
                tbl_headerunionstackcopy50_0.apply();
            } else if (hsiVar == 1w1) {
                tbl_headerunionstackcopy50_1.apply();
            } else if (hsiVar >= 1w1) {
                tbl_headerunionstackcopy50_2.apply();
            }
        } else if (hsiVar == 1w1) {
            tbl_headerunionstackcopy50_3.apply();
            if (hsiVar == 1w0) {
                tbl_headerunionstackcopy50_4.apply();
            } else if (hsiVar == 1w1) {
                tbl_headerunionstackcopy50_5.apply();
            } else if (hsiVar >= 1w1) {
                tbl_headerunionstackcopy50_6.apply();
            }
        }
        tbl_headerunionstackcopy51.apply();
    }
}

control Deparse(packet_out pkt, in Headers hdr) {
    apply {
        pkt.emit<H>(hdr.tag);
        pkt.emit<H>(hdr.dst[0].first);
        pkt.emit<H>(hdr.dst[0].second);
        pkt.emit<H>(hdr.dst[1].first);
        pkt.emit<H>(hdr.dst[1].second);
    }
}

V1Switch<Headers, Metadata>(Parse(), Verify(), TestIngress(), TestEgress(), Update(), Deparse()) main;
