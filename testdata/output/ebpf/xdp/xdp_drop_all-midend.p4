#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

struct ovs_packet {
}

parser Parser(packet_in packet, out ovs_packet hdr) {
    state start {
        transition accept;
    }
}

control Ingress(inout ovs_packet hdr, in xdp_input xin, out xdp_output xout) {
    @hidden action xdp_drop_all23() {
        xout.output_port = 32w0;
        xout.output_action = xdp_action.XDP_DROP;
    }
    @hidden table tbl_xdp_drop_all23 {
        actions = {
            xdp_drop_all23();
        }
        const default_action = xdp_drop_all23();
    }
    apply {
        tbl_xdp_drop_all23.apply();
    }
}

control Deparser(in ovs_packet hdrs, packet_out packet) {
    apply {
    }
}

xdp<ovs_packet>(Parser(), Ingress(), Deparser()) main;
