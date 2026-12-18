#include <core.p4>
#include <ubpf_model.p4>

header Ethernet {
    bit<48> destination;
    bit<48> source;
    bit<16> etherType;
}

header IPv4 {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3>  flags;
    bit<13> fragOffset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> checksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

header udp_t {
    bit<16> srcPort;
    bit<16> dstPort;
    bit<16> length_;
    bit<16> checksum;
}

struct Headers_t {
    Ethernet ethernet;
    IPv4     ipv4;
    udp_t    udp;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<Ethernet>(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            16w0x800: ipv4;
            default: reject;
        }
    }
    state ipv4 {
        p.extract<IPv4>(headers.ipv4);
        p.extract<udp_t>(headers.udp);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    @name("pipe.old_addr") bit<32> old_addr_0;
    @name("pipe.from") bit<16> from_0;
    @hidden action csum71() {
        old_addr_0 = headers.ipv4.dstAddr;
        headers.ipv4.dstAddr = 32w0x1020304;
        headers.ipv4.checksum = csum_replace4(headers.ipv4.checksum, old_addr_0, 32w0x1020304);
        from_0 = headers.udp.dstPort;
        headers.udp.dstPort = 16w0x400;
        headers.udp.checksum = csum_replace2(headers.udp.checksum, from_0, 16w0x400);
    }
    @hidden table tbl_csum71 {
        actions = {
            csum71();
        }
        const default_action = csum71();
    }
    apply {
        tbl_csum71.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action csum87() {
        packet.emit<Ethernet>(headers.ethernet);
        packet.emit<IPv4>(headers.ipv4);
        packet.emit<udp_t>(headers.udp);
    }
    @hidden table tbl_csum87 {
        actions = {
            csum87();
        }
        const default_action = csum87();
    }
    apply {
        tbl_csum87.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
