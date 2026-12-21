#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> value;
}

struct Headers {
    H tag;
    H src_first;
    H src_second;
    H dst_first;
    H dst_second;
}

struct Metadata {
}

parser Parse(packet_in pkt, out Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    @name("parsed_0_first") H parsed_0_first_0;
    @name("parsed_0_second") H parsed_0_second_0;
    @name("tmp") H tmp_5;
    @name("tmp_0") H tmp_6;
    state start {
        parsed_0_first_0.setInvalid();
        parsed_0_second_0.setInvalid();
        parsed_0_second_0.setInvalid();
        parsed_0_first_0.setInvalid();
        pkt.extract<H>(hdr.tag);
        transition select(hdr.tag.value) {
            8w0: first;
            8w1: second;
            default: copy;
        }
    }
    state first {
        pkt.extract<H>(parsed_0_first_0);
        parsed_0_second_0.setInvalid();
        transition copy;
    }
    state second {
        pkt.extract<H>(parsed_0_second_0);
        parsed_0_first_0.setInvalid();
        transition copy;
    }
    state copy {
        tmp_5 = parsed_0_first_0;
        tmp_6 = parsed_0_second_0;
        hdr.src_first.setInvalid();
        hdr.src_second.setInvalid();
        transition select(tmp_5.isValid()) {
            true: copy_true;
            false: copy_join;
        }
    }
    state copy_true {
        hdr.src_first = tmp_5;
        transition copy_join;
    }
    state copy_join {
        transition select(tmp_6.isValid()) {
            true: copy_true_0;
            false: copy_join_0;
        }
    }
    state copy_true_0 {
        hdr.src_second = tmp_6;
        transition copy_join_0;
    }
    state copy_join_0 {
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
    @hidden @name("headerunioncopy57") action headerunioncopy57_0() {
        @name("tmp_1") H tmp_7;
        @name("tmp_2") H tmp_8;
        @name("tmp_3") H tmp_9;
        @name("tmp_4") H tmp_10;
        hdr.dst_first.setValid();
        hdr.dst_second.setInvalid();
        tmp_7 = hdr.src_first;
        tmp_8 = hdr.src_second;
        hdr.dst_first.setInvalid();
        hdr.dst_second.setInvalid();
        if (tmp_7.isValid()) {
            hdr.dst_first = tmp_7;
        }
        if (tmp_8.isValid()) {
            hdr.dst_second = tmp_8;
        }
        tmp_9 = hdr.src_first;
        tmp_10 = hdr.src_second;
        hdr.dst_first.setInvalid();
        hdr.dst_second.setInvalid();
        if (tmp_9.isValid()) {
            hdr.dst_first = tmp_9;
        }
        if (tmp_10.isValid()) {
            hdr.dst_second = tmp_10;
        }
        sm.egress_spec = 9w1;
    }
    @hidden @name("tbl_headerunioncopy57") table tbl_headerunioncopy57_0 {
        actions = {
            headerunioncopy57_0();
        }
        const default_action = headerunioncopy57_0();
    }
    apply {
        tbl_headerunioncopy57_0.apply();
    }
}

control Deparse(packet_out pkt, in Headers hdr) {
    apply {
        pkt.emit<H>(hdr.tag);
        pkt.emit<H>(hdr.dst_first);
        pkt.emit<H>(hdr.dst_second);
    }
}

V1Switch<Headers, Metadata>(Parse(), Verify(), TestIngress(), TestEgress(), Update(), Deparse()) main;
