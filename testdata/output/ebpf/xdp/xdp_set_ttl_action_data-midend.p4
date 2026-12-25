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

struct action_md_t {
    bit<8> ttl;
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
    @name("Ingress.SetTTL_action") action SetTTL_action(@name("md") action_md_t md) {
        hd.ipv4.ttl = md.ttl;
        xout.output_action = xdp_action.XDP_PASS;
    }
    @name("Ingress.Fallback_action") action Fallback_action() {
        xout.output_action = xdp_action.XDP_PASS;
    }
    @name("Ingress.Drop_action") action Drop_action() {
        xout.output_action = xdp_action.XDP_DROP;
    }
    @name("Ingress.dstmactable") table dstmactable_0 {
        key = {
            hd.ethernet.protocol: exact @name("hd.ethernet.protocol");
            hd.ipv4.dstAddr     : exact @name("hd.ipv4.dstAddr");
        }
        actions = {
            Fallback_action();
            Drop_action();
            SetTTL_action();
        }
        default_action = Drop_action();
        implementation = hash_table(32w64);
    }
    @hidden action xdp_set_ttl_action_data91() {
        xout.output_port = 32w0;
    }
    @hidden table tbl_xdp_set_ttl_action_data91 {
        actions = {
            xdp_set_ttl_action_data91();
        }
        const default_action = xdp_set_ttl_action_data91();
    }
    apply {
        dstmactable_0.apply();
        tbl_xdp_set_ttl_action_data91.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_set_ttl_action_data97() {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
    @hidden table tbl_xdp_set_ttl_action_data97 {
        actions = {
            xdp_set_ttl_action_data97();
        }
        const default_action = xdp_set_ttl_action_data97();
    }
    apply {
        tbl_xdp_set_ttl_action_data97.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
