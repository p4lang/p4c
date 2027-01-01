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
    @name("Ingress.xact") xdp_action xact_0;
    @name("Ingress.l2_Fallback_action") action l2_Fallback_action() {
    }
    @name("Ingress.l2_Drop_action") action l2_Drop_action() {
    }
    @name("Ingress.l2table") table l2table_0 {
        key = {
            hd.ethernet.protocol: exact @name("hd.ethernet.protocol");
        }
        actions = {
            l2_Fallback_action();
            l2_Drop_action();
        }
        default_action = l2_Fallback_action();
        implementation = hash_table(32w64);
    }
    @name("Ingress.l3_Fallback_action") action l3_Fallback_action() {
        xact_0 = xdp_action.XDP_PASS;
    }
    @name("Ingress.l3_Drop_action") action l3_Drop_action() {
        xact_0 = xdp_action.XDP_DROP;
    }
    @name("Ingress.l3table") table l3table_0 {
        key = {
            hd.ipv4.dstAddr: exact @name("hd.ipv4.dstAddr");
        }
        actions = {
            l3_Fallback_action();
            l3_Drop_action();
        }
        default_action = l3_Fallback_action();
        implementation = hash_table(32w64);
    }
    @name("Ingress.l4_Fallback_action") action l4_Fallback_action() {
        xact_0 = xdp_action.XDP_PASS;
    }
    @name("Ingress.l4_Drop_action") action l4_Drop_action() {
        xact_0 = xdp_action.XDP_DROP;
    }
    @name("Ingress.l4table") table l4table_0 {
        key = {
            hd.icmp.typeCode: exact @name("hd.icmp.typeCode");
        }
        actions = {
            l4_Drop_action();
            l4_Fallback_action();
        }
        default_action = l4_Drop_action();
        implementation = hash_table(32w64);
    }
    @hidden action xdp_multiple_tables112() {
        xout.output_port = 32w0;
        xout.output_action = xact_0;
    }
    @hidden table tbl_xdp_multiple_tables112 {
        actions = {
            xdp_multiple_tables112();
        }
        const default_action = xdp_multiple_tables112();
    }
    apply {
        l2table_0.apply();
        l3table_0.apply();
        if (hd.icmp.isValid()) {
            l4table_0.apply();
        }
        tbl_xdp_multiple_tables112.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    apply {
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
