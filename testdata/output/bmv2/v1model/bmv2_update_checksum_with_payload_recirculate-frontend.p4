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
    @name("p.tmp") bool tmp;
    @name("p.tmp_0") bit<16> tmp_0;
    @name("p.tmp_1") bit<16> tmp_1;
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        tmp = m.is_recirculated;
        tmp_1 = pkt.lookahead<bit<16>>();
        tmp_0 = tmp_1;
        transition select(tmp, tmp_0) {
            (true, default): parse_h;
            default: accept;
        }
    }
    state parse_h {
        pkt.extract<H>(hdr.h);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (h.h.isValid() && h.h.a == 32w0x11223344) {
            h.eth_hdr.src_addr = 48w0xbbbb;
        }
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

control update(inout headers h, inout Meta m) {
    apply {
        update_checksum_with_payload<tuple<bit<48>, bit<48>>, bit<16>>(!h.h.isValid(), { h.eth_hdr.dst_addr, h.eth_hdr.src_addr }, h.eth_hdr.eth_type, HashAlgorithm.crc16);
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
        if (m.is_recirculated) {
            ;
        } else {
            m.is_recirculated = true;
            recirculate_preserving_field_list(8w0);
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
