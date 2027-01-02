#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

header H {
    bit<32> a;
}

struct headers {
    ethernet_t eth_hdr;
    H          h;
}

struct Meta {
    @field_list(0)
    bool is_recirculated;
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    @name("p.tmp_1") bit<16> tmp_1;
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        tmp_1 = pkt.lookahead<bit<16>>();
        transition select((bit<1>)m.is_recirculated, tmp_1) {
            (1w1, default): parse_h;
            default: accept;
        }
    }
    state parse_h {
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_update_checksum_with_payload_recirculate49() {
        h.eth_hdr.src_addr = 48w0xbbbb;
    }
    @hidden table tbl_bmv2_update_checksum_with_payload_recirculate49 {
        actions = {
            bmv2_update_checksum_with_payload_recirculate49();
        }
        const default_action = bmv2_update_checksum_with_payload_recirculate49();
    }
    apply {
        if (h.h.isValid() && h.h.a == 32w0x11223344) {
            tbl_bmv2_update_checksum_with_payload_recirculate49.apply();
        }
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

struct tuple_0 {
    bit<48> f0;
    bit<48> f1;
}

control update(inout headers h, inout Meta m) {
    apply {
        update_checksum_with_payload<tuple_0, bit<16>>(!h.h.isValid(), (tuple_0){f0 = h.eth_hdr.dst_addr,f1 = h.eth_hdr.src_addr}, h.eth_hdr.eth_type, HashAlgorithm.crc16);
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_update_checksum_with_payload_recirculate67() {
        m.is_recirculated = true;
        recirculate_preserving_field_list(8w0);
    }
    @hidden table tbl_bmv2_update_checksum_with_payload_recirculate67 {
        actions = {
            bmv2_update_checksum_with_payload_recirculate67();
        }
        const default_action = bmv2_update_checksum_with_payload_recirculate67();
    }
    apply {
        if (m.is_recirculated) {
            ;
        } else {
            tbl_bmv2_update_checksum_with_payload_recirculate67.apply();
        }
    }
}

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
        pkt.emit<H>(h.h);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
