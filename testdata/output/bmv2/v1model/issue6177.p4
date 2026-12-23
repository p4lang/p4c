#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header hdr {
    bit<16> t;
    bit<8>  l;
}

struct Header_t {
    hdr h;
}

struct Meta_t {
}

parser p(packet_in b, out Header_t h, inout Meta_t m, inout standard_metadata_t sm) {
    state start {
        b.extract(h.h);
        transition accept;
    }
}

control vrfy(inout Header_t h, inout Meta_t m) {
    apply {
    }
}

control update(inout Header_t h, inout Meta_t m) {
    apply {
    }
}

control egress(inout Header_t h, inout Meta_t m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out b, in Header_t h) {
    apply {
        b.emit(h.h);
    }
}

control ingress(inout Header_t h, inout Meta_t m, inout standard_metadata_t standard_meta) {
    action forward(bit<9> port) {
        standard_meta.egress_spec = port;
    }
    table t_ternary {
        key = {
            h.h.t: ternary;
        }
        actions = {
            forward;
        }
        default_action = forward(0);
        const entries = {
                        0x1 &&& 0xf : forward(1)@priority(3) ;
                        0x1181 : forward(2);
                        0x1001 &&& 0xf00f : forward(3)@priority(1) ;
        }
    }
    table t_mixed {
        key = {
            h.h.t: lpm;
            h.h.l: ternary;
        }
        actions = {
            forward;
        }
        default_action = forward(0);
        const entries = {
                        (0x1000 &&& 0xf000, 0x1 &&& 0xf) : forward(1);
                        (0x1180 &&& 0xfff0, 0x1 &&& 0xf) : forward(2);
        }
    }
    apply {
        if (h.h.t == 0x1181 && h.h.l == 0x11) {
            t_mixed.apply();
        } else {
            t_ternary.apply();
        }
    }
}

V1Switch(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
