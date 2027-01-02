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
    @name("pipe.sum") bit<32> sum_0;
    @name("pipe.i") bit<32> i_0;
    @name("pipe.step") bit<8> step_0;
    @hidden action forloop40() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloop40_0() {
        sum_0 = sum_0 + 32w2;
    }
    @hidden action forloop40_1() {
        sum_0 = sum_0 + 32w3;
    }
    @hidden action forloop35() {
        sum_0 = 32w0;
    }
    @hidden action forloop45() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloop45_0() {
        sum_0 = sum_0 + 32w1;
    }
    @hidden action forloop47() {
        pass = sum_0 == 32w14;
    }
    @hidden action forloop49() {
        pass = false;
    }
    @hidden table tbl_forloop35 {
        actions = {
            forloop35();
        }
        const default_action = forloop35();
    }
    @hidden table tbl_forloop40 {
        actions = {
            forloop40();
        }
        const default_action = forloop40();
    }
    @hidden table tbl_forloop40_0 {
        actions = {
            forloop40_0();
        }
        const default_action = forloop40_0();
    }
    @hidden table tbl_forloop40_1 {
        actions = {
            forloop40_1();
        }
        const default_action = forloop40_1();
    }
    @hidden table tbl_forloop45 {
        actions = {
            forloop45_0();
        }
        const default_action = forloop45_0();
    }
    @hidden table tbl_forloop45_0 {
        actions = {
            forloop45();
        }
        const default_action = forloop45();
    }
    @hidden table tbl_forloop47 {
        actions = {
            forloop47();
        }
        const default_action = forloop47();
    }
    @hidden table tbl_forloop49 {
        actions = {
            forloop49();
        }
        const default_action = forloop49();
    }
    apply {
        if (headers.ipv4.isValid()) {
            tbl_forloop35.apply();
            for (i_0 = 32w0, step_0 = 8w1; i_0 < 32w4; i_0 = i_0 + (bit<32>)step_0) {
                if (i_0 == 32w1) {
                    continue;
                } else if (i_0 == 32w3) {
                    break;
                } else {
                    tbl_forloop40.apply();
                }
            }
            for (i_0 = 32w0, step_0 = 8w1; i_0 < 32w4; i_0 = i_0 + (bit<32>)step_0) {
                if (i_0 == 32w1) {
                    continue;
                } else if (i_0 == 32w3) {
                    break;
                } else {
                    tbl_forloop40_0.apply();
                }
            }
            for (i_0 = 32w0, step_0 = 8w1; i_0 < 32w4; i_0 = i_0 + (bit<32>)step_0) {
                if (i_0 == 32w1) {
                    continue;
                } else if (i_0 == 32w3) {
                    break;
                } else {
                    tbl_forloop40_1.apply();
                }
            }
            tbl_forloop45.apply();
            tbl_forloop45_0.apply();
            tbl_forloop47.apply();
        } else {
            tbl_forloop49.apply();
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
