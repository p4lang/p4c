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

control Ingress(inout Headers hd, in xdp_input xin, out xdp_output xout) {
    @name("Ingress.xoutdrop") bool xoutdrop_0;
    @name("Ingress.tmp") xdp_action tmp;
    @name("Ingress.Fallback_action") action Fallback_action() {
        xoutdrop_0 = false;
    }
    @name("Ingress.Drop_action") action Drop_action() {
        xoutdrop_0 = true;
    }
    @name("Ingress.dstmactable") table dstmactable_0 {
        key = {
            hd.ethernet.protocol: exact @name("hd.ethernet.protocol");
        }
        actions = {
            Fallback_action();
            Drop_action();
        }
        default_action = Drop_action();
        implementation = hash_table(32w64);
    }
    @hidden action xdp_control_plane_table80() {
        tmp = xdp_action.XDP_DROP;
    }
    @hidden action xdp_control_plane_table80_0() {
        tmp = xdp_action.XDP_PASS;
    }
    @hidden action xdp_control_plane_table79() {
        xout.output_port = 32w0;
    }
    @hidden action xdp_control_plane_table80_1() {
        xout.output_action = tmp;
    }
    @hidden table tbl_xdp_control_plane_table79 {
        actions = {
            xdp_control_plane_table79();
        }
        const default_action = xdp_control_plane_table79();
    }
    @hidden table tbl_xdp_control_plane_table80 {
        actions = {
            xdp_control_plane_table80();
        }
        const default_action = xdp_control_plane_table80();
    }
    @hidden table tbl_xdp_control_plane_table80_0 {
        actions = {
            xdp_control_plane_table80_0();
        }
        const default_action = xdp_control_plane_table80_0();
    }
    @hidden table tbl_xdp_control_plane_table80_1 {
        actions = {
            xdp_control_plane_table80_1();
        }
        const default_action = xdp_control_plane_table80_1();
    }
    apply {
        dstmactable_0.apply();
        tbl_xdp_control_plane_table79.apply();
        if (xoutdrop_0) {
            tbl_xdp_control_plane_table80.apply();
        } else {
            tbl_xdp_control_plane_table80_0.apply();
        }
        tbl_xdp_control_plane_table80_1.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_control_plane_table86() {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
    @hidden table tbl_xdp_control_plane_table86 {
        actions = {
            xdp_control_plane_table86();
        }
        const default_action = xdp_control_plane_table86();
    }
    apply {
        tbl_xdp_control_plane_table86.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
