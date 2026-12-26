#include <core.p4>
#include <ebpf_model.p4>

@ethernetaddress typedef bit<48> EthernetAddress;
@ipv4address typedef bit<32> IPv4Address;
header Ethernet_h {
    EthernetAddress dstAddr;
    EthernetAddress srcAddr;
    bit<16>         etherType;
}

header IPv4_h {
    bit<4>      version;
    bit<4>      ihl;
    bit<8>      diffserv;
    bit<16>     totalLen;
    bit<16>     identification;
    bit<3>      flags;
    bit<13>     fragOffset;
    bit<8>      ttl;
    bit<8>      protocol;
    bit<16>     hdrChecksum;
    IPv4Address srcAddr;
    IPv4Address dstAddr;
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
    @name("pipe.a") bit<8> a_0;
    @name("pipe.i") bit<32> i_0;
    @name("pipe.step") bit<8> step_0;
    @name("pipe.j") bit<32> j_0;
    apply {
        if (headers.ipv4.isValid()) {
            sum_0 = 32w0;
            for (@name("pipe.a") bit<8> a_0 in 8w1 .. 8w3) {
                for (i_0 = 32w0, step_0 = 8w1; i_0 < 32w4; i_0 = i_0 + (bit<32>)step_0) {
                    if (i_0 == 32w1) {
                        continue;
                    } else if (i_0 == 32w3) {
                        break;
                    } else {
                        sum_0 = sum_0 + (bit<32>)a_0;
                    }
                }
            }
            for (j_0 = 32w0; j_0 < 32w8; j_0 = j_0 + 32w1) {
                if (j_0 == 32w2) {
                    break;
                } else {
                    sum_0 = sum_0 + 32w1;
                }
            }
            pass = sum_0 == 32w14;
        } else {
            pass = false;
        }
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
