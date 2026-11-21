#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}

header ipv4_t {
    bit<4>  version;
    bit<4>  ihl;
    bit<6>  dscp;
    bit<2>  ecn;
    bit<16> total_len;
    bit<16> identification;
    bit<1>  reserved;
    bit<1>  do_not_fragment;
    bit<1>  more_fragments;
    bit<13> frag_offset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> header_checksum;
    bit<32> src_addr;
    bit<32> dst_addr;
}

struct local_metadata_t {
    bit<16> l4_dst_port;
}

struct Headers {
    ethernet_t ethernet;
    ipv4_t     ipv4;
}

parser p(packet_in pkt, out Headers h, inout local_metadata_t local_metadata, inout standard_metadata_t stdmeta) {
    state start {
        local_metadata.l4_dst_port = 16w0;
        pkt.extract<ethernet_t>(h.ethernet);
        pkt.extract<ipv4_t>(h.ipv4);
        transition accept;
    }
}

control vrfy(inout Headers h, inout local_metadata_t local_metadata) {
    apply {
    }
}

control ingress(inout Headers h, inout local_metadata_t local_metadata, inout standard_metadata_t s) {
    @name("ingress.standard_metadata") standard_metadata_t standard_metadata_0;
    @name(".acl_drop") action acl_drop_0() {
        standard_metadata_0 = s;
        mark_to_drop(standard_metadata_0);
        s = standard_metadata_0;
    }
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("ingress.acl_ingress_table") table acl_ingress_table_0 {
        key = {
            h.ipv4.isValid()          : optional @name("is_ipv4");
            h.ethernet.ether_type     : ternary @name("ether_type");
            h.ethernet.dst_addr       : ternary @name("dst_mac");
            h.ipv4.src_addr           : ternary @name("src_ip");
            h.ipv4.dst_addr           : ternary @name("dst_ip");
            h.ipv4.ttl                : ternary @name("ttl");
            h.ipv4.dscp               : ternary @name("dscp");
            h.ipv4.ecn                : ternary @name("ecn");
            h.ipv4.protocol           : ternary @name("ip_protocol");
            local_metadata.l4_dst_port: ternary @name("l4_dst_port");
        }
        actions = {
            acl_drop_0();
            @defaultonly NoAction_1();
        }
        const default_action = NoAction_1();
    }
    apply {
        acl_ingress_table_0.apply();
    }
}

control egress(inout Headers h, inout local_metadata_t local_metadata, inout standard_metadata_t s) {
    apply {
    }
}

control update(inout Headers h, inout local_metadata_t local_metadata) {
    apply {
    }
}

control deparser(packet_out pkt, in Headers h) {
    apply {
        pkt.emit<Headers>(h);
    }
}

V1Switch<Headers, local_metadata_t>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
