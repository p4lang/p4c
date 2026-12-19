#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

header Ethernet {
    bit<48> source;
    bit<48> destination;
    bit<16> protocol;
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
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

struct Headers {
    Ethernet ethernet;
    IPv4     ipv4;
}

parser Parser(packet_in packet, out Headers hd) {
    state start {
        packet.extract<Ethernet>(hd.ethernet);
        transition select(hd.ethernet.protocol) {
            16w0x800: parse_ipv4;
            default: accept;
        }
    }
    state parse_ipv4 {
        packet.extract<IPv4>(hd.ipv4);
        transition select(hd.ipv4.protocol) {
            default: accept;
        }
    }
}

control Ingress(inout Headers hd, in xdp_input xin, out xdp_output xout) {
    @name("Ingress.tmp") bit<48> tmp_0;
    @name("Ingress.xact") xdp_action xact_0;
    @hidden action xdp_swap_mac_tx62() {
        tmp_0 = hd.ethernet.destination;
        hd.ethernet.destination = hd.ethernet.source;
        hd.ethernet.source = tmp_0;
        xact_0 = xdp_action.XDP_TX;
    }
    @hidden action xdp_swap_mac_tx57() {
        xact_0 = xdp_action.XDP_PASS;
    }
    @hidden action xdp_swap_mac_tx67() {
        xout.output_port = 32w0;
        xout.output_action = xact_0;
    }
    @hidden table tbl_xdp_swap_mac_tx57 {
        actions = {
            xdp_swap_mac_tx57();
        }
        const default_action = xdp_swap_mac_tx57();
    }
    @hidden table tbl_xdp_swap_mac_tx62 {
        actions = {
            xdp_swap_mac_tx62();
        }
        const default_action = xdp_swap_mac_tx62();
    }
    @hidden table tbl_xdp_swap_mac_tx67 {
        actions = {
            xdp_swap_mac_tx67();
        }
        const default_action = xdp_swap_mac_tx67();
    }
    apply {
        tbl_xdp_swap_mac_tx57.apply();
        if (hd.ipv4.isValid()) {
            tbl_xdp_swap_mac_tx62.apply();
        }
        tbl_xdp_swap_mac_tx67.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_swap_mac_tx74() {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
    @hidden table tbl_xdp_swap_mac_tx74 {
        actions = {
            xdp_swap_mac_tx74();
        }
        const default_action = xdp_swap_mac_tx74();
    }
    apply {
        tbl_xdp_swap_mac_tx74.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
