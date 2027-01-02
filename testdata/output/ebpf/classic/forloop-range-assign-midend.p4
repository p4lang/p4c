#include <core.p4>
#include <ebpf_model.p4>

header Ethernet_h {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header IPv4_h {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3>  flags;
    bit<13> fragOffset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

struct Headers_t {
    Ethernet_h ethernet;
    IPv4_h     ipv4;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<Ethernet_h>(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            16w0x800: ip;
            default: reject;
        }
    }
    state ip {
        p.extract<IPv4_h>(headers.ipv4);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @hidden action forlooprangeassign41() {
        pass = false;
    }
    @hidden action forlooprangeassign43() {
        pass = false;
    }
    @hidden table tbl_forlooprangeassign41 {
        actions = {
            forlooprangeassign41();
        }
        const default_action = forlooprangeassign41();
    }
    @hidden table tbl_forlooprangeassign43 {
        actions = {
            forlooprangeassign43();
        }
        const default_action = forlooprangeassign43();
    }
    apply {
        if (headers.ipv4.isValid()) {
            tbl_forlooprangeassign41.apply();
        } else {
            tbl_forlooprangeassign43.apply();
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
