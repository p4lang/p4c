#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header hdr {
    bit<8>  e;
    bit<16> t;
    bit<8>  l;
    bit<8>  r;
    bit<8>  v;
}

struct Header_t {
    hdr h;
}

struct Meta_t {
}

parser p(packet_in b, out Header_t h, inout Meta_t m, inout standard_metadata_t sm) {
    state start {
        b.extract<hdr>(h.h);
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
        b.emit<hdr>(h.h);
    }
}

control ingress(inout Header_t h, inout Meta_t m, inout standard_metadata_t standard_meta) {
    @name("ingress.a") action a() {
        standard_meta.egress_spec = 9w0;
    }
    @name("ingress.a") action a_1() {
        standard_meta.egress_spec = 9w0;
    }
    @name("ingress.a_with_control_params") action a_with_control_params(@name("x") bit<9> x) {
        standard_meta.egress_spec = x;
    }
    @name("ingress.a_with_control_params") action a_with_control_params_1(@name("x") bit<9> x_1) {
        standard_meta.egress_spec = x_1;
    }
    @name("ingress.t_ternary") table t_ternary_0 {
        key = {
            h.h.t: ternary @name("h.h.t");
        }
        actions = {
            a();
            a_with_control_params();
        }
        default_action = a();
        const entries = {
                        16w0x1111 &&& 16w0xf : a_with_control_params(9w1)@priority(3) ;
                        16w0x181 &&& 16w0xfff : a_with_control_params(9w2);
                        16w0x1181 &&& 16w0xf00f : a_with_control_params(9w3)@priority(1) ;
        }
    }
    @name("ingress.t_mixed") table t_mixed_0 {
        key = {
            h.h.t: lpm @name("h.h.t");
            h.h.l: ternary @name("h.h.l");
        }
        actions = {
            a_1();
            a_with_control_params_1();
        }
        default_action = a_1();
        const entries = {
                        (16w0x1000 &&& 16w0xf000, 8w0x1 &&& 8w0xf) : a_with_control_params_1(9w1);
                        (16w0x1180 &&& 16w0xfff0, 8w0x1 &&& 8w0xf) : a_with_control_params_1(9w2);
        }
    }
    apply {
        if (h.h.l == 8w0x11) {
            t_mixed_0.apply();
        } else {
            t_ternary_0.apply();
        }
    }
}

V1Switch<Header_t, Meta_t>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
