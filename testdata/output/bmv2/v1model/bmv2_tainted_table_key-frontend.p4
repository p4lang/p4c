#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> eth_type;
}

struct headers {
    ethernet_t eth_hdr;
}

struct Meta {
}

parser p(packet_in pkt, out headers hdr, inout Meta m, inout standard_metadata_t sm) {
    state start {
        pkt.extract<ethernet_t>(hdr.eth_hdr);
        transition accept;
    }
}

control ingress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.set_output_port") action set_output_port(@name("out_port") bit<9> out_port) {
        hash<bit<9>, bit<16>, tuple<bit<48>, bit<9>, bit<16>>, bit<16>>(sm.egress_spec, HashAlgorithm.crc16, 16w0, { h.eth_hdr.dst_addr, out_port, 16w0xaaaa }, 16w65535);
    }
    @name("ingress.forward_table") table forward_table_0 {
        key = {
            h.eth_hdr.src_addr: exact @name("h.eth_hdr.src_addr");
        }
        actions = {
            NoAction_1();
            set_output_port();
        }
        default_action = NoAction_1();
    }
    apply {
        h.eth_hdr.src_addr = 48w1;
        forward_table_0.apply();
    }
}

control vrfy(inout headers h, inout Meta m) {
    apply {
    }
}

control update(inout headers h, inout Meta m) {
    apply {
    }
}

control egress(inout headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out pkt, in headers h) {
    apply {
        pkt.emit<ethernet_t>(h.eth_hdr);
    }
}

V1Switch<headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
