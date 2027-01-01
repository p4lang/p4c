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

header icmp_t {
    bit<16> typeCode;
    bit<16> hdrChecksum;
}

struct Headers {
    Ethernet ethernet;
    IPv4     ipv4;
    icmp_t   icmp;
}

struct output_md_t {
    bit<32> port;
}

struct pushvlan_md_t {
    bit<16> tci;
    bit<16> proto;
}

struct settunnel_md_t {
    bit<32> ip_dst;
    bit<32> ip_src;
    bit<64> tun_id;
    bit<16> flags;
}

struct action_md_t {
    output_md_t    output;
    pushvlan_md_t  pushvlan;
    settunnel_md_t settunnel;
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
            8w1: parse_icmp;
            default: accept;
        }
    }
    state parse_icmp {
        packet.extract<icmp_t>(hd.icmp);
        transition accept;
    }
}

control Ingress(inout Headers hd, in xdp_input xin, out xdp_output xout) {
    @name("Ingress.outport") bit<32> outport_0;
    @name("Ingress.bitmap") bit<32> bitmap_0;
    @name("Ingress.action_md") action_md_t action_md_0;
    @name("Ingress.xact") xdp_action xact_0;
    @name("Ingress.output") action output_1() {
        outport_0 = action_md_0.output.port;
        xact_0 = xdp_action.XDP_DROP;
    }
    @name("Ingress.push_vlan") action push_vlan() {
    }
    @name("Ingress.set_tunnel") action set_tunnel() {
    }
    @name("Ingress.fallback") action fallback() {
        xact_0 = xdp_action.XDP_PASS;
    }
    @name("Ingress.exec_action") action exec_action(@name("__bitmap") bit<32> __bitmap, @name("md") action_md_t md) {
        bitmap_0 = __bitmap;
        action_md_0 = md;
    }
    @name("Ingress.action_bitmap") table action_bitmap_0 {
        key = {
            hd.ethernet.protocol: exact @name("hd.ethernet.protocol");
        }
        actions = {
            fallback();
            exec_action();
        }
        default_action = fallback();
        implementation = hash_table(32w64);
    }
    apply {
        outport_0 = 32w0;
        bitmap_0 = 32w0;
        xact_0 = xdp_action.XDP_PASS;
        action_md_0.output.port = 32w0;
        action_bitmap_0.apply();
        if (bitmap_0 & 32w2 != 32w0) {
            push_vlan();
        }
        if (bitmap_0 & 32w4 != 32w0) {
            set_tunnel();
        }
        if (bitmap_0 & 32w1 != 32w0) {
            output_1();
        }
        xout.output_port = outport_0;
        xout.output_action = xact_0;
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    apply {
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
