#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

header Ethernet {
    bit<48> destination;
    bit<48> source;
    bit<16> protocol;
}

header myhdr_t {
    bit<32> id;
    bit<32> timestamp;
}

struct Headers {
    Ethernet ethernet;
    myhdr_t  myhdr;
}

parser Parser(packet_in packet, out Headers hd) {
    state start {
        packet.extract<Ethernet>(hd.ethernet);
        transition select(hd.ethernet.protocol) {
            default: accept;
        }
    }
}

control Ingress(inout Headers hdr, in xdp_input xin, out xdp_output xout) {
    @hidden action xdp_encap_header41() {
        hdr.myhdr.id = 32w0xfefefefe;
        hdr.myhdr.timestamp = 32w0x12345678;
        hdr.myhdr.setValid();
        xout.output_port = 32w0;
        xout.output_action = xdp_action.XDP_PASS;
    }
    @hidden table tbl_xdp_encap_header41 {
        actions = {
            xdp_encap_header41();
        }
        const default_action = xdp_encap_header41();
    }
    apply {
        tbl_xdp_encap_header41.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_encap_header51() {
        packet.emit<myhdr_t>(hdrs.myhdr);
        packet.emit<Ethernet>(hdrs.ethernet);
    }
    @hidden table tbl_xdp_encap_header51 {
        actions = {
            xdp_encap_header51();
        }
        const default_action = xdp_encap_header51();
    }
    apply {
        tbl_xdp_encap_header51.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
