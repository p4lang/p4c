#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

header some {
    bit<32> b;
}

struct ovs_packet {
    some some;
}

parser Parser(packet_in packet, out ovs_packet hdr) {
    state start {
        hdr.some.setValid();
        hdr.some.b = 32w0;
        transition accept;
    }
}

control Ingress(inout ovs_packet hdr, in xdp_input xin, out xdp_output xout) {
    @hidden action xdp_conditional_emit29() {
        xout.output_port = 32w0;
        xout.output_action = xdp_action.XDP_DROP;
    }
    @hidden table tbl_xdp_conditional_emit29 {
        actions = {
            xdp_conditional_emit29();
        }
        const default_action = xdp_conditional_emit29();
    }
    apply {
        tbl_xdp_conditional_emit29.apply();
    }
}

control Deparser(in ovs_packet hdrs, packet_out packet) {
    @hidden action xdp_conditional_emit37() {
        packet.emit<some>(hdrs.some);
    }
    @hidden table tbl_xdp_conditional_emit37 {
        actions = {
            xdp_conditional_emit37();
        }
        const default_action = xdp_conditional_emit37();
    }
    apply {
        if (hdrs.some.isValid() && hdrs.some.b != 32w0) {
            tbl_xdp_conditional_emit37.apply();
        }
    }
}

xdp<ovs_packet>(Parser(), Ingress(), Deparser()) main;
