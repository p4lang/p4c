#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

header Ethernet {
    bit<48> destination;
    bit<48> source;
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
        transition accept;
    }
}

control Ingress(inout Headers hdr, in xdp_input xin, out xdp_output xout) {
    @name("Ingress.tmp") xdp_action tmp;
    @hidden action xdp_drop_non_ipv4l56() {
        tmp = xdp_action.XDP_DROP;
    }
    @hidden action xdp_drop_non_ipv4l56_0() {
        tmp = xdp_action.XDP_PASS;
    }
    @hidden action xdp_drop_non_ipv4l55() {
        xout.output_port = 32w0;
    }
    @hidden action xdp_drop_non_ipv4l56_1() {
        xout.output_action = tmp;
    }
    @hidden table tbl_xdp_drop_non_ipv4l55 {
        actions = {
            xdp_drop_non_ipv4l55();
        }
        const default_action = xdp_drop_non_ipv4l55();
    }
    @hidden table tbl_xdp_drop_non_ipv4l56 {
        actions = {
            xdp_drop_non_ipv4l56();
        }
        const default_action = xdp_drop_non_ipv4l56();
    }
    @hidden table tbl_xdp_drop_non_ipv4l56_0 {
        actions = {
            xdp_drop_non_ipv4l56_0();
        }
        const default_action = xdp_drop_non_ipv4l56_0();
    }
    @hidden table tbl_xdp_drop_non_ipv4l56_1 {
        actions = {
            xdp_drop_non_ipv4l56_1();
        }
        const default_action = xdp_drop_non_ipv4l56_1();
    }
    apply {
        tbl_xdp_drop_non_ipv4l55.apply();
        if (hdr.ethernet.protocol != 16w0x800) {
            tbl_xdp_drop_non_ipv4l56.apply();
        } else {
            tbl_xdp_drop_non_ipv4l56_0.apply();
        }
        tbl_xdp_drop_non_ipv4l56_1.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_drop_non_ipv4l62() {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
    @hidden table tbl_xdp_drop_non_ipv4l62 {
        actions = {
            xdp_drop_non_ipv4l62();
        }
        const default_action = xdp_drop_non_ipv4l62();
    }
    apply {
        tbl_xdp_drop_non_ipv4l62.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
